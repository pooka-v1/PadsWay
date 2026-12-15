#include "Ds4ReplicaEncoder.h"
#include <algorithm>
#include <cmath>

namespace Ds4Replica {

namespace {

// [-1,1] -> int16 sensor value. The engine reads int16 / 32768 (ImuConfig::gyroScale), so this
// is its exact inverse for any value that came from a sensor; +1.0 saturates to 32767.
int16_t toSensorValue(float normalized) {
    float scaled = std::round(normalized * 32768.0f);
    return static_cast<int16_t>(std::clamp(scaled, -32768.0f, 32767.0f));
}

uint16_t toTouchCoordinate(float pos01, uint16_t maxValue) {
    float scaled = std::round(std::clamp(pos01, 0.0f, 1.0f) * static_cast<float>(maxValue));
    return static_cast<uint16_t>(scaled);
}

}  // namespace

Motion encodeMotion(const GamepadState& state) {
    Motion m;
    if (state.gyroActive) {
        m.gyroX = toSensorValue(-state.gyroX);
        m.gyroY = toSensorValue(-state.gyroY);
        m.gyroZ = toSensorValue(-state.gyroZ);
    }
    if (state.accelActive) {
        m.accelX = toSensorValue(-state.accelX);
        m.accelY = toSensorValue(state.accelZ);
        m.accelZ = toSensorValue(state.accelY);
    }
    return m;
}

TouchFinger packTouchFinger(bool down, uint8_t trackingId, float x01, float y01) {
    TouchFinger f;
    f.isUpTracking = static_cast<uint8_t>((down ? 0x00 : 0x80) | (trackingId & 0x7F));
    if (!down) return f;   // a lifted finger keeps its id, position bytes zero

    uint16_t x = toTouchCoordinate(x01, kTouchMaxX);
    uint16_t y = toTouchCoordinate(y01, kTouchMaxY);
    f.data[0] = static_cast<uint8_t>(x & 0xFF);
    f.data[1] = static_cast<uint8_t>(((x >> 8) & 0x0F) | ((y & 0x0F) << 4));
    f.data[2] = static_cast<uint8_t>((y >> 4) & 0xFF);
    return f;
}

TouchFinger TouchTracker::trackFinger(FingerSlot& slot, bool down, float x01, float y01) {
    if (down && !slot.down) {
        slot.id  = m_nextId;
        m_nextId = static_cast<uint8_t>((m_nextId + 1) & 0x7F);
    }
    slot.down = down;
    return packTouchFinger(down, slot.id, x01, y01);
}

TouchTracker::Frame TouchTracker::update(const GamepadState& state) {
    Frame frame;
    frame.finger1       = trackFinger(m_finger1, state.touch1Active, state.touch1X, state.touch1Y);
    frame.finger2       = trackFinger(m_finger2, state.touch2Active, state.touch2X, state.touch2Y);
    frame.packetCounter = m_packetCounter++;
    return frame;
}

uint16_t timestampFromMicros(uint64_t micros) {
    return static_cast<uint16_t>((micros * 3 / 16) & 0xFFFF);
}

}  // namespace Ds4Replica
