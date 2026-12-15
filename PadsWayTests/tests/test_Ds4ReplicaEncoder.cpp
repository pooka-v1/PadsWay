#include "output/Ds4ReplicaEncoder.h"
#include <catch2/catch_amalgamated.hpp>

using namespace Ds4Replica;

// ─── encodeMotion ─────────────────────────────────────────────────────────────

namespace {
// What the engine holds after reading a DS4 v2 report with these raw sensor values, following
// that pad's controllers.json mapping (gyro X/Y/Z inverted; accel X inverted, accel Y read from
// the report's accel Z and accel Z from its accel Y). scale = 1 / 32768, as in ImuConfig.
GamepadState engineStateFromDs4Raw(int16_t gx, int16_t gy, int16_t gz,
                                   int16_t ax, int16_t ay, int16_t az) {
    constexpr float kScale = 1.0f / 32768.0f;
    GamepadState s;
    s.gyroActive  = true;
    s.gyroX       = -gx * kScale;
    s.gyroY       = -gy * kScale;
    s.gyroZ       = -gz * kScale;
    s.accelActive = true;
    s.accelX      = -ax * kScale;
    s.accelY      =  az * kScale;
    s.accelZ      =  ay * kScale;
    return s;
}
}  // namespace

TEST_CASE("encodeMotion gives a DS4 back its own raw report values", "[Ds4Replica]") {
    GamepadState s = engineStateFromDs4Raw(100, -200, 300, -50, 8000, 120);

    Motion m = encodeMotion(s);

    REQUIRE(m.gyroX  == 100);
    REQUIRE(m.gyroY  == -200);
    REQUIRE(m.gyroZ  == 300);
    REQUIRE(m.accelX == -50);
    REQUIRE(m.accelY == 8000);
    REQUIRE(m.accelZ == 120);
}

TEST_CASE("encodeMotion reads 0 for a pad without IMU", "[Ds4Replica]") {
    GamepadState s;            // gyroActive/accelActive false
    s.gyroX  = 0.5f;           // stale values must not leak through
    s.accelZ = 0.5f;

    Motion m = encodeMotion(s);

    REQUIRE(m.gyroX  == 0);
    REQUIRE(m.accelY == 0);
}

TEST_CASE("encodeMotion saturates a full-scale reading to the int16 limits", "[Ds4Replica]") {
    GamepadState s;
    s.gyroActive = true;
    s.gyroX = -1.0f;           // inverted -> +1.0 -> 32768 does not fit
    s.gyroY =  1.0f;           // inverted -> -1.0 -> -32768 fits

    Motion m = encodeMotion(s);

    REQUIRE(m.gyroX == 32767);
    REQUIRE(m.gyroY == -32768);
}

// ─── packTouchFinger ──────────────────────────────────────────────────────────

TEST_CASE("packTouchFinger packs 12-bit X and Y like a DS4", "[Ds4Replica]") {
    TouchFinger f = packTouchFinger(true, 5, 0.5f, 0.5f);   // x = 960 (0x3C0), y = 471 (0x1D7)

    REQUIRE(f.isUpTracking == 0x05);
    REQUIRE(f.data[0] == 0xC0);    // X low byte
    REQUIRE(f.data[1] == 0x73);    // X high nibble 0x3 | Y low nibble 0x7 << 4
    REQUIRE(f.data[2] == 0x1D);    // Y high byte
}

TEST_CASE("packTouchFinger maps the surface corners to the DS4 resolution", "[Ds4Replica]") {
    TouchFinger f = packTouchFinger(true, 0, 1.0f, 1.0f);

    uint16_t x = static_cast<uint16_t>(f.data[0] | ((f.data[1] & 0x0F) << 8));
    uint16_t y = static_cast<uint16_t>((f.data[1] >> 4) | (f.data[2] << 4));
    REQUIRE(x == kTouchMaxX);
    REQUIRE(y == kTouchMaxY);
}

TEST_CASE("packTouchFinger marks a lifted finger and keeps its id", "[Ds4Replica]") {
    TouchFinger f = packTouchFinger(false, 9, 0.3f, 0.3f);

    REQUIRE(f.isUpTracking == (0x80 | 9));
    REQUIRE(f.data[0] == 0);
    REQUIRE(f.data[1] == 0);
    REQUIRE(f.data[2] == 0);
}

// ─── TouchTracker ─────────────────────────────────────────────────────────────

namespace {
GamepadState fingerDown(float x, float y) {
    GamepadState s;
    s.touch1Active = true;
    s.touch1X = x;
    s.touch1Y = y;
    return s;
}
uint8_t idOf(const TouchFinger& f) { return f.isUpTracking & 0x7F; }
}  // namespace

TEST_CASE("TouchTracker keeps the id while the finger drags", "[Ds4Replica]") {
    TouchTracker tracker;
    auto first = tracker.update(fingerDown(0.2f, 0.2f));
    auto drag  = tracker.update(fingerDown(0.4f, 0.3f));

    REQUIRE((first.finger1.isUpTracking & 0x80) == 0);
    REQUIRE(idOf(drag.finger1) == idOf(first.finger1));
}

TEST_CASE("TouchTracker gives a new touch a new id", "[Ds4Replica]") {
    TouchTracker tracker;
    auto first  = tracker.update(fingerDown(0.2f, 0.2f));
    auto lifted = tracker.update(GamepadState{});
    auto second = tracker.update(fingerDown(0.2f, 0.2f));

    REQUIRE((lifted.finger1.isUpTracking & 0x80) != 0);
    REQUIRE(idOf(lifted.finger1) == idOf(first.finger1));
    REQUIRE(idOf(second.finger1) != idOf(first.finger1));
}

TEST_CASE("TouchTracker gives each finger its own id", "[Ds4Replica]") {
    TouchTracker tracker;
    GamepadState s = fingerDown(0.2f, 0.2f);
    s.touch2Active = true;
    s.touch2X = 0.8f;
    s.touch2Y = 0.8f;

    auto frame = tracker.update(s);

    REQUIRE(idOf(frame.finger1) != idOf(frame.finger2));
}

TEST_CASE("TouchTracker wraps the 7-bit id", "[Ds4Replica]") {
    TouchTracker tracker;
    uint8_t lastId = 0;
    for (int i = 0; i < 128; ++i) {
        lastId = idOf(tracker.update(fingerDown(0.5f, 0.5f)).finger1);
        tracker.update(GamepadState{});
    }
    REQUIRE(lastId == 127);
    REQUIRE(idOf(tracker.update(fingerDown(0.5f, 0.5f)).finger1) == 0);
}

TEST_CASE("TouchTracker advances the packet counter every frame", "[Ds4Replica]") {
    TouchTracker tracker;
    auto a = tracker.update(GamepadState{});
    auto b = tracker.update(GamepadState{});
    REQUIRE(static_cast<uint8_t>(b.packetCounter - a.packetCounter) == 1);
}

// ─── timestampFromMicros ──────────────────────────────────────────────────────

TEST_CASE("timestampFromMicros counts in 16/3 us units and wraps at 16 bits", "[Ds4Replica]") {
    REQUIRE(timestampFromMicros(0) == 0);
    REQUIRE(timestampFromMicros(16) == 3);
    REQUIRE(timestampFromMicros(349525) == 65535);   // 349525 * 3 / 16 = 65535.9
    REQUIRE(timestampFromMicros(349526) == 0);       // 65536.1 -> wraps
}
