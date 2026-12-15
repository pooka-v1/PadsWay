#pragma once
#include "../GamepadState.h"
#include <array>
#include <cstdint>

// Virtual DS4 replica: encodes the parts of a DualShock 4 input report that the engine's
// Xbox-shaped model leaves out — motion (gyro/accel) and the touchpad — in the exact units and
// layout a real DS4 sends, so whoever reads the virtual pad sees a real DS4. ViGEm-free on
// purpose (unit-testable); ViGEmDs4OutputAdapter copies the result into a DS4_REPORT_EX.
//
// What reaches GamepadState is already the replica (see the comment above PhysicalGyro in
// ComponentTypes.h): unassigned components only, IMU in DS4 units. Anything else reads 0 —
// a pad without gyro or touch looks, on the virtual DS4, like a pad without them.
namespace Ds4Replica {

// Touchpad resolution of a real DS4: X 0..1919, Y 0..942.
inline constexpr uint16_t kTouchMaxX = 1919;
inline constexpr uint16_t kTouchMaxY = 942;

// Raw sensor values in DS4 report order (gyro pitch/yaw/roll, then accel X/Y/Z).
struct Motion {
    int16_t gyroX  = 0;
    int16_t gyroY  = 0;
    int16_t gyroZ  = 0;
    int16_t accelX = 0;
    int16_t accelY = 0;
    int16_t accelZ = 0;
};

// Engine IMU frame -> DS4 native frame. The engine frame is whatever each pad's controllers.json
// entry maps its sensor to; this is the inverse of the DS4 v2 entry (all three gyro axes
// inverted; accel X inverted, accel Y and Z swapped), so a DS4 comes out bit-identical to its
// own report and any other pad lands on DS4 axes.
Motion encodeMotion(const GamepadState& state);

// One finger slot of a DS4 touch packet: isUpTracking bit 7 = 1 when lifted, bits 0-6 = touch
// id; data = 12-bit X and 12-bit Y, the middle byte holding X's high nibble and Y's low nibble.
struct TouchFinger {
    uint8_t                isUpTracking = 0x80;
    std::array<uint8_t, 3> data{};
};

// x01/y01: finger position in [0,1], origin top-left (GamepadState::touch1X/Y convention).
TouchFinger packTouchFinger(bool down, uint8_t trackingId, float x01, float y01);

// Gives each new finger-down a fresh 7-bit touch id and keeps it until the finger lifts, as a
// real DS4 does — apps use the id to tell a new touch from the same finger dragging.
class TouchTracker {
public:
    struct Frame {
        TouchFinger finger1;
        TouchFinger finger2;
        uint8_t     packetCounter = 0;
    };

    Frame update(const GamepadState& state);

private:
    struct FingerSlot {
        bool    down = false;
        uint8_t id   = 0;
    };

    TouchFinger trackFinger(FingerSlot& slot, bool down, float x01, float y01);

    FingerSlot m_finger1;
    FingerSlot m_finger2;
    uint8_t    m_nextId        = 0;
    uint8_t    m_packetCounter = 0;
};

// DS4 report timestamp: a 16-bit counter in units of 16/3 us (~5.33 us) that wraps around.
// Motion consumers derive the time step from it, so it must follow real time.
uint16_t timestampFromMicros(uint64_t micros);

}  // namespace Ds4Replica
