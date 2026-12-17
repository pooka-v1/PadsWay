#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include "GamepadState.h"
#include "ControllerConfig.h"   // TouchpadConfig

// ─── Component identifiers ────────────────────────────────────────────────────

enum class ComponentId : uint8_t {
    BtnA, BtnB, BtnX, BtnY,
    BtnLB, BtnRB, BtnL3, BtnR3,
    BtnBack, BtnStart, BtnHome,
    DpadUp, DpadDown, DpadLeft, DpadRight,
    TriggerL, TriggerR,
    LeftXPos,  LeftXNeg,  LeftYPos,  LeftYNeg,
    RightXPos, RightXNeg, RightYPos, RightYNeg,
    Touchpad, Gyro, Accel,
    // 8BitDo extra paddles (not present on standard XInput controllers)
    BtnL4, BtnR4,     // short paddles (L4 / R4)
    BtnLP, BtnRP,     // long  paddles (L5 / R5)
    BtnMute,          // microphone mute (DualSense)
    _Count   // always last — used to dimension the array
};

// Touch = the virtual DS4's touchpad click; the Xbox output has no equivalent and ignores it.
enum class ButtonId    : uint8_t { A, B, X, Y, LB, RB, L3, R3, Back, Start, Home, Touch };
enum class DpadDir     : uint8_t { Up, Down, Left, Right };
enum class TriggerSide : uint8_t { L, R };

enum class StickSlotId : uint8_t {
    LeftXPos,  LeftXNeg,  LeftYPos,  LeftYNeg,
    RightXPos, RightXNeg, RightYPos, RightYNeg
};

enum class GyroHalf    : uint8_t { XPos, XNeg, YPos, YNeg, ZPos, ZNeg };
enum class MouseAxis   : uint8_t { X, Y };
enum class MouseButton : uint8_t { Left, Right, Middle, Forward, Back };

// ─── VirtualTarget ────────────────────────────────────────────────────────────

struct VirtualButton     { ButtonId    id;                 };
struct VirtualDpadDir    { DpadDir     dir;                };
struct VirtualTrigger    { TriggerSide side;               };  // proportional
struct VirtualStickSlot  { StickSlotId slot;               };  // → StickAccumulator
struct VirtualKeyboard   { std::vector<uint8_t> keys;      };
struct VirtualMacro      { std::string name;               };
struct VirtualMouseClick { MouseButton button;             };
struct VirtualMouseMove  { MouseAxis axis; float speed; bool invert = false; };  // speed: px/s at full
struct VirtualBot        { std::string name;               };
struct VirtualPassthrough{                                 };  // routes to natural equivalent

using VirtualTarget = std::variant<
    VirtualButton,
    VirtualDpadDir,
    VirtualTrigger,
    VirtualStickSlot,
    VirtualKeyboard,
    VirtualMacro,
    VirtualMouseClick,
    VirtualMouseMove,
    VirtualBot,
    VirtualPassthrough
>;

// ─── Range / RangedHalfAxis ───────────────────────────────────────────────────

struct Range {
    float         from;    // [0.0, 1.0]
    float         to;      // [0.0, 1.0]
    VirtualTarget target;
    // Digital target assigned to the whole travel (no explicit ranges): `from` is then just the
    // activation margin, measured after the stick's deadzone/max so drift inside the deadzone
    // never presses it. Explicit ranges keep comparing against the raw stick position.
    bool          wholeTravel = false;
};

struct RangedHalfAxis {
    std::vector<Range> ranges;
    // empty = implicit VirtualPassthrough
};

// Remaps a magnitude in [0, 1] through a deadzone/max pair, see ARCHITECTURE.md "Calibracion
// de entrada": below deadzone reads 0, at/above max reads 1, linear in between. Shared by
// StickAccumulator::flush() (applied to the combined vector's magnitude) and physical triggers
// (applied directly, they're already a scalar). deadzone=0/max=1 is a no-op.
inline float applyDeadzoneMax(float mag, float deadzone, float max) {
    float range = max - deadzone;
    if (range > 1e-6f) return std::clamp((mag - deadzone) / range, 0.0f, 1.0f);
    return mag >= max ? 1.0f : 0.0f;
}

// Signed version of applyDeadzoneMax() for one gyro/accel axis reading in [-1, 1] — takes the
// magnitude through the same deadzone/max remap and restores the sign. Unlike sticks/triggers,
// `max` isn't a physical ceiling here (the sensor has no mechanical stop): max<1 boosts
// sensitivity (full output before the raw signal saturates), max>1 softens it (the raw signal
// alone never quite reaches full output) — see ARCHITECTURE.md "Calibracion de entrada".
inline float applyDeadzoneMaxSigned(float value, float deadzone, float max) {
    float sign = value < 0.0f ? -1.0f : 1.0f;
    return sign * applyDeadzoneMax(std::fabs(value), deadzone, max);
}

// Deadzone/max pair for one gyro or accel axis — see applyDeadzoneMaxSigned(). Mirrors
// ImuConfig's per-axis calibration fields (ControllerConfig.h) without duplicating its
// offset/scale/invert fields, which HIDInputSource owns.
struct ImuAxisCalibration {
    float deadzone = 0.0f;
    float max      = 1.0f;
};

// Reshapes one touch axis position (touch1X/Y's own [0,1] scale) through that axis's max,
// expressed as magnitude-from-pad-center — same convention as TouchpadConfig::xMax/yMax (see its
// comment in ControllerConfig.h): recenters on 0.5, runs the signed offset through
// applyDeadzoneMaxSigned() with no deadzone, maps back to [0,1]. max=1 (the default) is a no-op.
inline float applyTouchAxisCalib(float pos01, float max) {
    float offset = (pos01 - 0.5f) * 2.0f;
    float shaped = applyDeadzoneMaxSigned(offset, 0.0f, max);
    return std::clamp(shaped * 0.5f + 0.5f, 0.0f, 1.0f);
}

// True if this touch axis position's raw magnitude-from-center already exceeds max — used to
// gate Raton mode (PadEngine.cpp): a touch resting past the calibrated edge (e.g. an accidental
// grip contact near the physical border) generates no cursor movement at all, rather than being
// silently clamped to the edge like Analogico/Zonas do via applyTouchAxisCalib() above.
inline bool touchAxisBeyondMax(float pos01, float max) {
    float offset = std::fabs((pos01 - 0.5f) * 2.0f);
    return offset > max;
}

// ─── Accumulators ─────────────────────────────────────────────────────────────

struct StickAccumulator {
    float xPos = 0, xNeg = 0, yPos = 0, yNeg = 0;

    // calib: radial deadzone/max applied to the combined vector — a single pair for both axes
    // so a stick feels the same in every direction. Default {0, 1} is a no-op, so existing
    // callers are unaffected.
    void flush(float& outX, float& outY, const StickCalibration& calib = {}) const {
        float vx = xPos - xNeg, vy = yPos - yNeg;
        float mag = std::sqrt(vx * vx + vy * vy);
        if (mag > 1.0f) { vx /= mag; vy /= mag; mag = 1.0f; }

        float shaped = applyDeadzoneMax(mag, calib.deadzone, calib.max);
        float scale  = mag > 1e-6f ? shaped / mag : 0.0f;
        outX = vx * scale;
        outY = vy * scale;
    }
};

struct GyroAccumulator {
    float xPos = 0, xNeg = 0;
    float yPos = 0, yNeg = 0;
    float zPos = 0, zNeg = 0;

    void flush(float& outX, float& outY, float& outZ) const {
        outX = std::clamp(xPos - xNeg, -1.0f, 1.0f);
        outY = std::clamp(yPos - yNeg, -1.0f, 1.0f);
        outZ = std::clamp(zPos - zNeg, -1.0f, 1.0f);
    }
};

// ─── Physical component types ─────────────────────────────────────────────────

// Process signature convention:
//   PhysicalButton / PhysicalDpadDir  → pressed: physical activation state this frame
//   PhysicalTrigger / PhysicalAnalogDir → value: normalized magnitude [0.0, 1.0]
//   PhysicalTouchpad                  → physical: full physical GamepadState snapshot
//   PhysicalGyro / PhysicalAccel      → calibrated + raw snapshots and the replica scale
// PhysicalController extracts the right physical value per ComponentId before dispatching.

struct PhysicalButton {
    uint8_t       bit;      // position in HID report (1-based)
    VirtualTarget target;

    void process(bool pressed, GamepadState& out,
                 StickAccumulator& left, StickAccumulator& right, GyroAccumulator& gyro) const;
};

struct PhysicalDpadDir {
    DpadDir       dir;
    VirtualTarget target;

    void process(bool active, GamepadState& out,
                 StickAccumulator& left, StickAccumulator& right, GyroAccumulator& gyro) const;
};

struct PhysicalTrigger {
    TriggerSide    side;
    RangedHalfAxis axis;

    void process(float value, GamepadState& out,
                 StickAccumulator& left, StickAccumulator& right, GyroAccumulator& gyro) const;
};

struct PhysicalAnalogDir {
    StickSlotId    slot;    // physical position: LeftXPos, RightYNeg, ...
    RangedHalfAxis axis;

    // calib: this half-axis's stick deadzone/max (leftStickCalib/rightStickCalib), applied to
    // any target that bypasses the StickAccumulator (MouseMove, Keyboard, Trigger, Bot, Macro,
    // Button, Dpad...) — see applyRangedHalfAxis()'s directDeadzone/directMax comment.
    void process(float value, GamepadState& out,
                 StickAccumulator& left, StickAccumulator& right, GyroAccumulator& gyro,
                 const StickCalibration& calib) const;
};

// Boton/Superficie split (see ARCHITECTURE.md "Touchpad"). All 5 surface modes (Unassigned,
// Mouse, Analog, Gesture, Zones) have real behavior in process() below.
struct PhysicalTouchpad {
    TouchpadConfig cfg;
    // Boton channel (btnTouch) target — same mechanism as PhysicalButton::target, applied on top
    // of the raw out.btnTouch passthrough when physical.btnTouch is true.
    VirtualTarget clickTarget = VirtualPassthrough{};

    // Analog "both" mode only: which half each finger's current touch session is locked onto,
    // decided once at finger-down and held for the whole session even if the finger later
    // crosses the midline without lifting — see process()'s "both" branch. Mutable so process()
    // can stay logically const (this is session bookkeeping, not a mapping decision).
    mutable bool touch1SessionActive = false;
    mutable bool touch2SessionActive = false;
    mutable bool touch1OnRightHalf   = false;
    mutable bool touch2OnRightHalf   = false;

    void process(const GamepadState& physical, GamepadState& out,
                 StickAccumulator& left, StickAccumulator& right, GyroAccumulator& gyro) const;
};

// IMU process() inputs: `calibrated` (per-axis deadzone/max applied) drives the actions assigned
// to each half-axis; an unassigned (passthrough) half copies `raw` times `replicaScale` instead —
// the virtual DS4 replica, which must carry what the sensor really reads, in DS4 units, not the
// calibrated curve. An assigned half writes nothing to the accumulator: on the virtual pad that
// half doesn't exist, like a physical button bound to something else.
struct PhysicalGyro {
    RangedHalfAxis xPos, xNeg;
    RangedHalfAxis yPos, yNeg;
    RangedHalfAxis zPos, zNeg;

    void process(const GamepadState& calibrated, const GamepadState& raw, float replicaScale,
                 GamepadState& out,
                 StickAccumulator& left, StickAccumulator& right, GyroAccumulator& gyro) const;
};

// Accelerometer (gravity/orientation) — same shape as PhysicalGyro, but the letter of each axis
// does NOT share gyro's pitch/yaw/roll semantics: accelX = lateral tilt (roll-equivalent),
// accelY = frontal tilt (pitch-equivalent), accelZ = normal/gravity (face up/down at rest, no
// rotational gesture of its own). See BindingWizard.cpp classifyGyro()/finishGyroRound() and
// REFERENCE.md. GyroAccumulator is reused here too — it accumulates any 3-axis half-axis
// passthrough, not something gyro-specific.
struct PhysicalAccel {
    RangedHalfAxis xPos, xNeg;
    RangedHalfAxis yPos, yNeg;
    RangedHalfAxis zPos, zNeg;

    // Same inputs as PhysicalGyro::process() — see the comment above PhysicalGyro.
    void process(const GamepadState& calibrated, const GamepadState& raw, float replicaScale,
                 GamepadState& out,
                 StickAccumulator& left, StickAccumulator& right, GyroAccumulator& accel) const;
};

using PhysicalComponent = std::variant<
    PhysicalButton,
    PhysicalDpadDir,
    PhysicalTrigger,
    PhysicalAnalogDir,
    PhysicalTouchpad,
    PhysicalGyro,
    PhysicalAccel
>;

// ─── Modifier mask ────────────────────────────────────────────────────────────

// Bit i corresponds to the modifier at index i in PhysicalController::modifierSources.
// uint8_t supports up to 8 modifiers (256 combinations).
using ModifierMask = uint8_t;
constexpr ModifierMask kModNone = 0x00;

// ─── PhysicalController ───────────────────────────────────────────────────────

static constexpr size_t kComponentCount = static_cast<size_t>(ComponentId::_Count);

struct PhysicalController {
    std::string configId;   // ControllerConfig::config_id of the entry this was built from
    std::string name;

    // Radial deadzone/max applied to the combined virtual stick output in process() — see
    // ARCHITECTURE.md "Calibracion de entrada". Set from ControllerConfig::leftStickCalib/
    // rightStickCalib by rebuildPhysicalControllerFromConfig().
    StickCalibration leftStickCalib;
    StickCalibration rightStickCalib;

    // Deadzone/max applied to the physical trigger's own [0,1] reading in process() — set from
    // ControllerConfig::triggerLCalib/triggerRCalib by rebuildPhysicalControllerFromConfig().
    TriggerCalibration triggerLCalib;
    TriggerCalibration triggerRCalib;

    // Deadzone/gain applied to each gyro/accel axis before PhysicalGyro/PhysicalAccel see it —
    // set from ControllerConfig::imu by rebuildPhysicalControllerFromConfig().
    ImuAxisCalibration gyroXCalib, gyroYCalib, gyroZCalib;
    ImuAxisCalibration accelXCalib, accelYCalib, accelZCalib;

    // Virtual DS4 replica: per-sensor unit factors (ImuConfig::gyroReplicaScale/accelReplicaScale),
    // applied to the raw readings process() copies to the output's gyro/accel. 0 = never replicated.
    float gyroReplicaScale  = 1.0f;
    float accelReplicaScale = 1.0f;

    // Which ComponentIds act as modifiers (order defines the bit in ModifierMask).
    // Any component type is valid: button, dpad direction, trigger, analog dir, touchpad, gyro.
    // Analog sources (trigger, analog dir) use a configurable threshold to determine "active".
    // A modifier source can simultaneously have its own VirtualTarget in the base layer.
    std::vector<ComponentId> modifierSources;

    // Base layer (always present)
    std::array<std::optional<PhysicalComponent>, kComponentCount> baseLayer;

    // Per-modifier-combination overrides. Only explicitly defined combinations exist in the map.
    // Example with LP=bit0, RP=bit1:
    //   mask 0x01 → LP held
    //   mask 0x02 → RP held
    //   mask 0x03 → LP+RP held simultaneously
    std::map<ModifierMask, std::array<std::optional<PhysicalComponent>, kComponentCount>> modifierLayers;

    // Two-pass processing:
    //   Pass 1: evaluate modifierSources → build active ModifierMask
    //   Pass 2: for each ComponentId, resolve from modifierLayers[mask] first, then baseLayer
    // physical: GamepadState populated by the input source with raw physical values.
    // output:   GamepadState to receive the remapped virtual values.
    void process(const GamepadState& physical, GamepadState& output) const;

    std::optional<PhysicalComponent>& operator[](ComponentId id) {
        return baseLayer[static_cast<size_t>(id)];
    }
    const std::optional<PhysicalComponent>& operator[](ComponentId id) const {
        return baseLayer[static_cast<size_t>(id)];
    }
};
