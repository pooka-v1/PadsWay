#include "ComponentTypes.h"
#include <algorithm>
#include <variant>

// ─── Internal helpers ─────────────────────────────────────────────────────────

// Writes a VirtualTarget to the output GamepadState.
// value: [0.0, 1.0] — proportional for analog targets, 1.0 for binary targets.
// VirtualKeyboard, VirtualMacro, VirtualMouseClick, VirtualBot are marker targets:
// their activation is detected by PadEngine by inspecting the PhysicalComponent
// directly. process() does not write anything for them.
static void applyVirtualTarget(const VirtualTarget& vt, float value,
                                GamepadState& out,
                                StickAccumulator& left, StickAccumulator& right,
                                GyroAccumulator& gyro,
                                float dirSign = 1.0f) {
    std::visit([&](const auto& v) {
        using T = std::decay_t<decltype(v)>;

        if constexpr (std::is_same_v<T, VirtualButton>) {
            if (value <= 0.0f) return;
            switch (v.id) {
                case ButtonId::A:     out.btnA     = true; break;
                case ButtonId::B:     out.btnB     = true; break;
                case ButtonId::X:     out.btnX     = true; break;
                case ButtonId::Y:     out.btnY     = true; break;
                case ButtonId::LB:    out.btnLB    = true; break;
                case ButtonId::RB:    out.btnRB    = true; break;
                case ButtonId::L3:    out.btnL3    = true; break;
                case ButtonId::R3:    out.btnR3    = true; break;
                case ButtonId::Back:  out.btnBack  = true; break;
                case ButtonId::Start: out.btnStart = true; break;
                case ButtonId::Home:  out.btnHome  = true; break;
                case ButtonId::Touch: out.btnTouch = true; break;
            }
        } else if constexpr (std::is_same_v<T, VirtualDpadDir>) {
            if (value <= 0.0f) return;
            switch (v.dir) {
                case DpadDir::Up:    out.dpadUp    = true; break;
                case DpadDir::Down:  out.dpadDown  = true; break;
                case DpadDir::Left:  out.dpadLeft  = true; break;
                case DpadDir::Right: out.dpadRight = true; break;
            }
        } else if constexpr (std::is_same_v<T, VirtualTrigger>) {
            float tv = std::clamp(value, 0.0f, 1.0f);
            if (v.side == TriggerSide::L) out.triggerL = std::max(out.triggerL, tv);
            else                          out.triggerR = std::max(out.triggerR, tv);
        } else if constexpr (std::is_same_v<T, VirtualStickSlot>) {
            float sv = std::clamp(value, 0.0f, 1.0f);
            switch (v.slot) {
                case StickSlotId::LeftXPos:  left.xPos  = std::max(left.xPos,  sv); break;
                case StickSlotId::LeftXNeg:  left.xNeg  = std::max(left.xNeg,  sv); break;
                case StickSlotId::LeftYPos:  left.yPos  = std::max(left.yPos,  sv); break;
                case StickSlotId::LeftYNeg:  left.yNeg  = std::max(left.yNeg,  sv); break;
                case StickSlotId::RightXPos: right.xPos = std::max(right.xPos, sv); break;
                case StickSlotId::RightXNeg: right.xNeg = std::max(right.xNeg, sv); break;
                case StickSlotId::RightYPos: right.yPos = std::max(right.yPos, sv); break;
                case StickSlotId::RightYNeg: right.yNeg = std::max(right.yNeg, sv); break;
            }
        } else if constexpr (std::is_same_v<T, VirtualMouseMove>) {
            float mv = value * dirSign * v.speed;
            if (v.invert) mv = -mv;
            if (v.axis == MouseAxis::X) out.mouseX += mv;
            else                        out.mouseY += mv;
        }
        // VirtualKeyboard, VirtualMacro, VirtualMouseClick, VirtualBot, VirtualPassthrough:
        // handled externally — process() does not write to GamepadState for these.
    }, vt);
}

// Returns true if a VirtualTarget is proportional (value passes through as-is).
// False = binary (use value=1.0 when the range threshold is met).
static bool isProportionalTarget(const VirtualTarget& vt) {
    return std::holds_alternative<VirtualTrigger>(vt) ||
           std::holds_alternative<VirtualStickSlot>(vt) ||
           std::holds_alternative<VirtualMouseMove>(vt) ||
           std::holds_alternative<VirtualPassthrough>(vt);
}

// Applies a RangedHalfAxis given the current physical value in [0.0, 1.0].
// passthrough: called when the active range targets VirtualPassthrough or ranges are empty.
// directDeadzone/directMax: deadzone/max shaping for targets that bypass the stick accumulator
// (MouseMove, Keyboard, Trigger, Bot, Macro, Button, Dpad...). VirtualStickSlot targets still
// land in the accumulator, whose own flush() already applies the stick's radial deadzone/max —
// shaping here too would apply it twice, so those keep reading the raw value. Callers that
// already shape `value` themselves before this call (Trigger, Gyro, Accel) pass the defaults
// (no-op), since their target never round-trips through an accumulator either way.
template<typename PassthroughFn>
static void applyRangedHalfAxis(const RangedHalfAxis& rha, float value,
                                  PassthroughFn passthrough,
                                  GamepadState& out,
                                  StickAccumulator& left, StickAccumulator& right,
                                  GyroAccumulator& gyro,
                                  float dirSign = 1.0f,
                                  float directDeadzone = 0.0f,
                                  float directMax = 1.0f) {
    if (rha.ranges.empty()) {
        passthrough(value);
        return;
    }
    for (const auto& r : rha.ranges) {
        const float position = r.wholeTravel ? applyDeadzoneMax(value, directDeadzone, directMax) : value;
        if (position < r.from || position > r.to) continue;
        if (std::holds_alternative<VirtualPassthrough>(r.target)) {
            passthrough(value);
        } else {
            float dispatchValue = std::holds_alternative<VirtualStickSlot>(r.target)
                                   ? value
                                   : applyDeadzoneMax(value, directDeadzone, directMax);
            // Proportional only when from==0.0f (direct passthrough assignment).
            // Explicit range entries (from>0) are always binary per mapping invariant.
            float effective = (isProportionalTarget(r.target) && r.from == 0.0f) ? dispatchValue : 1.0f;
            applyVirtualTarget(r.target, effective, out, left, right, gyro, dirSign);
        }
        break;  // first matching range wins
    }
}

// Reads the physical pressed state for button and dpad ComponentIds.
static bool physPressed(ComponentId id, const GamepadState& s) {
    switch (id) {
        case ComponentId::BtnA:      return s.btnA;
        case ComponentId::BtnB:      return s.btnB;
        case ComponentId::BtnX:      return s.btnX;
        case ComponentId::BtnY:      return s.btnY;
        case ComponentId::BtnLB:     return s.btnLB;
        case ComponentId::BtnRB:     return s.btnRB;
        case ComponentId::BtnL3:     return s.btnL3;
        case ComponentId::BtnR3:     return s.btnR3;
        case ComponentId::BtnBack:   return s.btnBack;
        case ComponentId::BtnStart:  return s.btnStart;
        case ComponentId::BtnHome:   return s.btnHome;
        case ComponentId::DpadUp:    return s.dpadUp;
        case ComponentId::DpadDown:  return s.dpadDown;
        case ComponentId::DpadLeft:  return s.dpadLeft;
        case ComponentId::DpadRight: return s.dpadRight;
        case ComponentId::BtnL4:     return s.btnL4;
        case ComponentId::BtnR4:     return s.btnR4;
        case ComponentId::BtnLP:     return s.btnLP;
        case ComponentId::BtnRP:     return s.btnRP;
        case ComponentId::BtnMute:   return s.btnMute;
        default:                     return false;
    }
}

// Extracts the positive half-axis magnitude [0.0, 1.0] for a given StickSlotId.
static float physHalfAxis(StickSlotId slot, const GamepadState& s) {
    switch (slot) {
        case StickSlotId::LeftXPos:  return s.leftX  > 0.0f ?  s.leftX  : 0.0f;
        case StickSlotId::LeftXNeg:  return s.leftX  < 0.0f ? -s.leftX  : 0.0f;
        case StickSlotId::LeftYPos:  return s.leftY  > 0.0f ?  s.leftY  : 0.0f;
        case StickSlotId::LeftYNeg:  return s.leftY  < 0.0f ? -s.leftY  : 0.0f;
        case StickSlotId::RightXPos: return s.rightX > 0.0f ?  s.rightX : 0.0f;
        case StickSlotId::RightXNeg: return s.rightX < 0.0f ? -s.rightX : 0.0f;
        case StickSlotId::RightYPos: return s.rightY > 0.0f ?  s.rightY : 0.0f;
        case StickSlotId::RightYNeg: return s.rightY < 0.0f ? -s.rightY : 0.0f;
        default:                     return 0.0f;
    }
}

// ─── PhysicalButton ───────────────────────────────────────────────────────────

void PhysicalButton::process(bool pressed, GamepadState& out,
                              StickAccumulator& left, StickAccumulator& right,
                              GyroAccumulator& gyro) const {
    if (!pressed) return;
    applyVirtualTarget(target, 1.0f, out, left, right, gyro);
}

// ─── PhysicalDpadDir ──────────────────────────────────────────────────────────

void PhysicalDpadDir::process(bool active, GamepadState& out,
                               StickAccumulator& left, StickAccumulator& right,
                               GyroAccumulator& gyro) const {
    if (!active) return;
    if (std::holds_alternative<VirtualPassthrough>(target)) {
        switch (dir) {
            case DpadDir::Up:    out.dpadUp    = true; break;
            case DpadDir::Down:  out.dpadDown  = true; break;
            case DpadDir::Left:  out.dpadLeft  = true; break;
            case DpadDir::Right: out.dpadRight = true; break;
        }
    } else {
        applyVirtualTarget(target, 1.0f, out, left, right, gyro);
    }
}

// ─── PhysicalTrigger ──────────────────────────────────────────────────────────

void PhysicalTrigger::process(float value, GamepadState& out,
                               StickAccumulator& left, StickAccumulator& right,
                               GyroAccumulator& gyro) const {
    auto passthrough = [&](float v) {
        if (side == TriggerSide::L) out.triggerL = std::max(out.triggerL, v);
        else                        out.triggerR = std::max(out.triggerR, v);
    };
    applyRangedHalfAxis(axis, value, passthrough, out, left, right, gyro);
}

// ─── PhysicalAnalogDir ────────────────────────────────────────────────────────

void PhysicalAnalogDir::process(float value, GamepadState& out,
                                  StickAccumulator& left, StickAccumulator& right,
                                  GyroAccumulator& gyro, const StickCalibration& calib) const {
    // Neg slots carry the magnitude of the negative direction (always [0,1]).
    // VirtualMouseMove needs the signed value to know which way to move the cursor.
    float dirSign = (slot == StickSlotId::LeftXNeg  || slot == StickSlotId::LeftYNeg ||
                     slot == StickSlotId::RightXNeg || slot == StickSlotId::RightYNeg)
                    ? -1.0f : 1.0f;

    auto passthrough = [&](float v) {
        switch (slot) {
            case StickSlotId::LeftXPos:  left.xPos  = std::max(left.xPos,  v); break;
            case StickSlotId::LeftXNeg:  left.xNeg  = std::max(left.xNeg,  v); break;
            case StickSlotId::LeftYPos:  left.yPos  = std::max(left.yPos,  v); break;
            case StickSlotId::LeftYNeg:  left.yNeg  = std::max(left.yNeg,  v); break;
            case StickSlotId::RightXPos: right.xPos = std::max(right.xPos, v); break;
            case StickSlotId::RightXNeg: right.xNeg = std::max(right.xNeg, v); break;
            case StickSlotId::RightYPos: right.yPos = std::max(right.yPos, v); break;
            case StickSlotId::RightYNeg: right.yNeg = std::max(right.yNeg, v); break;
        }
    };
    applyRangedHalfAxis(axis, value, passthrough, out, left, right, gyro, dirSign,
                         calib.deadzone, calib.max);
}

// ─── PhysicalTouchpad ────────────────────────────────────────────────────────

void PhysicalTouchpad::process(const GamepadState& physical, GamepadState& out,
                                StickAccumulator& left, StickAccumulator& right,
                                GyroAccumulator& gyro) const {
    // Shaped once here, through this device's own xMax/yMax (see TouchpadConfig's comment in
    // ControllerConfig.h) — everything below (passthrough, Analog, Zones) reads these instead of
    // physical.touch1X/Y directly, same "shape once, consume everywhere" pattern
    // PhysicalGyro/PhysicalAccel use for shapedPhysical in process() above. physical.touch1X/Y
    // itself stays raw — Scanner/PadView's physical-side display and the Calibracion widget still
    // need the unshaped reading.
    float t1x = applyTouchAxisCalib(physical.touch1X, cfg.xMax);
    float t1y = applyTouchAxisCalib(physical.touch1Y, cfg.yMax);
    float t2x = applyTouchAxisCalib(physical.touch2X, cfg.xMax);
    float t2y = applyTouchAxisCalib(physical.touch2Y, cfg.yMax);

    // Virtual DS4 replica of the surface: the raw finger positions (what a DS4 would report, not
    // the xMax/yMax-shaped ones), only while the surface is unassigned. Any surface mode (Mouse,
    // Analog, Gesture, Zones) gives the surface to other actions, so the virtual pad reads as
    // untouched — like a physical button bound to something else. Read only by the DS4 output
    // adapter. Mouse-mode routing (touchDelta -> mouse movement) is handled by the input source's
    // applyTouchpad(), on the raw reading. Analog-mode routing (stick accumulator) is below.
    // Both branches write every field: the input source's applyTouchpad() has already put the raw
    // touch into `out` before process() runs, so the assigned case must clear it explicitly.
    const bool replicateSurface = cfg.surfaceMode == TouchpadSurfaceMode::Unassigned;
    out.touch1Active = replicateSurface && physical.touch1Active;
    out.touch1X      = replicateSurface ? physical.touch1X : 0.0f;
    out.touch1Y      = replicateSurface ? physical.touch1Y : 0.0f;
    out.touch2Active = replicateSurface && physical.touch2Active;
    out.touch2X      = replicateSurface ? physical.touch2X : 0.0f;
    out.touch2Y      = replicateSurface ? physical.touch2Y : 0.0f;
    out.touchDeltaX = physical.touchDeltaX;
    out.touchDeltaY = physical.touchDeltaY;

    // Boton channel: unbound (VirtualPassthrough), the click replicates as the virtual DS4's
    // touchpad click; bound, it fires its target instead and the virtual click stays released —
    // same rule as PhysicalButton. Only ever sets btnTouch, never clears it: another component
    // bound to ButtonId::Touch may have pressed it already this frame (`out` starts zeroed).
    if (physical.btnTouch) {
        if (std::holds_alternative<VirtualPassthrough>(clickTarget)) out.btnTouch = true;
        else applyVirtualTarget(clickTarget, 1.0f, out, left, right, gyro);
    }

    // Analog channel: the surface behaves as a real analog stick — absolute finger position,
    // recentered on the surface's own geometric middle, feeds the chosen stick's accumulator
    // directly (same StickCalibration/flush() pipeline any physical stick uses). No per-direction
    // action assignment here by design (that's Zonas/Movimiento's job) — see ARCHITECTURE.md
    // "Touchpad" -> "Analogico". Finger up contributes nothing this frame, so the stick reads 0,
    // same as releasing a physical stick.
    if (cfg.surfaceMode == TouchpadSurfaceMode::Analog && !cfg.analogStickTarget.empty()) {
        // rawX/rawY in [0,1]; centerX/halfWidthX pick which slice of the surface maps to this
        // stick's full [-1,1] range — the whole surface for "left"/"right", one half of it for
        // "both" (split-lr-2: left half of the pad -> left stick, right half -> right stick).
        auto applyFinger = [&](bool active, float rawX, float rawY, StickAccumulator& target,
                                float centerX, float halfWidthX) {
            if (!active) return;
            float sx = std::clamp((rawX - centerX) / halfWidthX, -1.0f, 1.0f);
            // touch Y grows downward like screen coordinates; stick Y+ is "up" (see
            // pad.left_y_pos = "Arriba"), so this axis is inverted relative to X.
            float sy = -std::clamp((rawY - 0.5f) * 2.0f, -1.0f, 1.0f);
            if (sx > 0.0f) target.xPos = std::max(target.xPos,  sx);
            else           target.xNeg = std::max(target.xNeg, -sx);
            if (sy > 0.0f) target.yPos = std::max(target.yPos,  sy);
            else           target.yNeg = std::max(target.yNeg, -sy);
        };

        if (cfg.analogStickTarget == "both") {
            // Each finger drives whichever stick corresponds to the half of the surface it
            // *started* on — locked for the whole touch session (see touch1OnRightHalf's
            // comment), not re-evaluated every frame. Without the lock, dragging a finger across
            // the midline mid-gesture would hand control to the other stick, which reads as the
            // stick "jumping" to whatever the other hand happens to be doing.
            auto applyBothFinger = [&](bool active, float rawX, float rawY,
                                       bool& sessionActive, bool& onRightHalf) {
                if (!active) { sessionActive = false; return; }
                if (!sessionActive) {
                    onRightHalf   = rawX >= 0.5f;
                    sessionActive = true;
                }
                applyFinger(true, rawX, rawY, onRightHalf ? right : left,
                            onRightHalf ? 0.75f : 0.25f, 0.25f);
            };
            applyBothFinger(physical.touch1Active, t1x, t1y,
                            touch1SessionActive, touch1OnRightHalf);
            applyBothFinger(physical.touch2Active, t2x, t2y,
                            touch2SessionActive, touch2OnRightHalf);
        } else {
            StickAccumulator& target = (cfg.analogStickTarget == "right") ? right : left;
            applyFinger(physical.touch1Active, t1x, t1y, target,
                        0.5f, 0.5f);
        }
    }

    // Zones channel: which region (if any) each finger currently sits in, resolved here so
    // PadEngine's per-region action dispatch (VirtualButton/Trigger/Bot/Macro/Keyboard/MouseClick,
    // reusing the same ButtonAction vocabulary as dpadActions) only has to read the result off
    // GamepadState instead of re-running hit-testing itself. No action dispatch here — that stays
    // out-of-band in PadEngine.cpp, same split as Boton's clickTarget (VirtualTarget, resolved
    // inline above) vs Keyboard/Mouse/Macro/Bot touch actions (handled outside the Component
    // System). See ARCHITECTURE.md "Touchpad" -> "Zonas".
    out.activeTouchZone1.clear();
    out.activeTouchZone2.clear();
    if (cfg.surfaceMode == TouchpadSurfaceMode::Zones && !cfg.zones.empty()) {
        // A finger past the calibrated xMax/yMax edge on either axis sits in the dead border
        // outside the usable rectangle — no region match at all, not saturated into whichever
        // region the pad's physical edge happens to land in (that's what t1x/t1y's clamp inside
        // applyTouchAxisCalib would otherwise do). Matches the design agreed for Zonas (see
        // TouchpadConfig's xMax/yMax comment): "reparte las regiones en menos espacio, con un
        // borde muerto fuera" — a real dead zone, same treatment Raton mode already gets via
        // touchAxisBeyondMax() in PadEngine.cpp. Checked against the RAW physical position (the
        // literal physical border), same reasoning as that call site.
        auto zoneIdFor = [&](bool active, float rawX, float rawY, float x, float y) -> std::string {
            if (!active) return {};
            if (touchAxisBeyondMax(rawX, cfg.xMax) || touchAxisBeyondMax(rawY, cfg.yMax)) return {};
            const TouchZoneRegion* r = hitTestTouchZone(cfg.zones, x, y);
            return r ? r->id : std::string{};
        };
        out.activeTouchZone1 = zoneIdFor(physical.touch1Active, physical.touch1X, physical.touch1Y, t1x, t1y);
        out.activeTouchZone2 = zoneIdFor(physical.touch2Active, physical.touch2X, physical.touch2Y, t2x, t2y);
    }
}

// ─── PhysicalGyro ─────────────────────────────────────────────────────────────

// Positive part of a signed reading: the magnitude one half-axis carries (0 for the other half).
static float positivePart(float signedValue) {
    return signedValue > 0.0f ? signedValue : 0.0f;
}

void PhysicalGyro::process(const GamepadState& calibrated, const GamepadState& raw,
                            float replicaScale, GamepadState& out,
                            StickAccumulator& left, StickAccumulator& right,
                            GyroAccumulator& gyro) const {
    // Per-axis passthrough (replica) or remapped output via RangedHalfAxis.
    out.gyroActive = calibrated.gyroActive;
    if (!calibrated.gyroActive) return;

    // dirSign: which way VirtualMouseMove should push the cursor for this half-axis. Neg
    // half-axes carry the magnitude of the negative reading (always >=0, see positivePart),
    // so without this the sign information is lost and MouseMove would push the same direction
    // for both halves of the axis — see PhysicalAnalogDir::process()'s identical reasoning.
    // replicaHalf: what this half writes when unassigned — the raw reading in DS4 units, see the
    // comment above PhysicalGyro in ComponentTypes.h.
    auto applyHalf = [&](const RangedHalfAxis& rha, float calibratedSigned, float dirSign,
                          float replicaHalf, float& accumHalf) {
        applyRangedHalfAxis(rha, positivePart(calibratedSigned),
                            [&](float) { accumHalf = std::max(accumHalf, replicaHalf); },
                            out, left, right, gyro, dirSign);
    };

    applyHalf(xPos,  calibrated.gyroX,  1.0f, positivePart( raw.gyroX * replicaScale), gyro.xPos);
    applyHalf(xNeg, -calibrated.gyroX, -1.0f, positivePart(-raw.gyroX * replicaScale), gyro.xNeg);
    applyHalf(yPos,  calibrated.gyroY,  1.0f, positivePart( raw.gyroY * replicaScale), gyro.yPos);
    applyHalf(yNeg, -calibrated.gyroY, -1.0f, positivePart(-raw.gyroY * replicaScale), gyro.yNeg);
    applyHalf(zPos,  calibrated.gyroZ,  1.0f, positivePart( raw.gyroZ * replicaScale), gyro.zPos);
    applyHalf(zNeg, -calibrated.gyroZ, -1.0f, positivePart(-raw.gyroZ * replicaScale), gyro.zNeg);
}

// ─── PhysicalAccel ─────────────────────────────────────────────────────────────

void PhysicalAccel::process(const GamepadState& calibrated, const GamepadState& raw,
                             float replicaScale, GamepadState& out,
                             StickAccumulator& left, StickAccumulator& right,
                             GyroAccumulator& accel) const {
    // Per-axis passthrough (replica) or remapped output via RangedHalfAxis. Same shape as
    // PhysicalGyro::process() — see the struct comment for the axis-letter caveat.
    out.accelActive = calibrated.accelActive;
    if (!calibrated.accelActive) return;

    // dirSign and replicaHalf — see the identical comments in PhysicalGyro::process().
    auto applyHalf = [&](const RangedHalfAxis& rha, float calibratedSigned, float dirSign,
                          float replicaHalf, float& accumHalf) {
        applyRangedHalfAxis(rha, positivePart(calibratedSigned),
                            [&](float) { accumHalf = std::max(accumHalf, replicaHalf); },
                            out, left, right, accel, dirSign);
    };

    applyHalf(xPos,  calibrated.accelX,  1.0f, positivePart( raw.accelX * replicaScale), accel.xPos);
    applyHalf(xNeg, -calibrated.accelX, -1.0f, positivePart(-raw.accelX * replicaScale), accel.xNeg);
    applyHalf(yPos,  calibrated.accelY,  1.0f, positivePart( raw.accelY * replicaScale), accel.yPos);
    applyHalf(yNeg, -calibrated.accelY, -1.0f, positivePart(-raw.accelY * replicaScale), accel.yNeg);
    applyHalf(zPos,  calibrated.accelZ,  1.0f, positivePart( raw.accelZ * replicaScale), accel.zPos);
    applyHalf(zNeg, -calibrated.accelZ, -1.0f, positivePart(-raw.accelZ * replicaScale), accel.zNeg);
}

// ─── PhysicalController::process() ───────────────────────────────────────────

void PhysicalController::process(const GamepadState& physical, GamepadState& output) const {
    StickAccumulator accumLeft, accumRight;
    GyroAccumulator  accumGyro;
    GyroAccumulator  accumAccel;

    // Gyro/accel readings with per-axis deadzone/max applied — see ARCHITECTURE.md
    // "Calibracion de entrada". PhysicalGyro/PhysicalAccel drive their assigned actions from this
    // copy (their replica passthrough reads `physical`); everything else (buttons, touchpad, ...)
    // keeps using the raw state.
    GamepadState shapedPhysical = physical;
    shapedPhysical.gyroX  = applyDeadzoneMaxSigned(physical.gyroX,  gyroXCalib.deadzone,  gyroXCalib.max);
    shapedPhysical.gyroY  = applyDeadzoneMaxSigned(physical.gyroY,  gyroYCalib.deadzone,  gyroYCalib.max);
    shapedPhysical.gyroZ  = applyDeadzoneMaxSigned(physical.gyroZ,  gyroZCalib.deadzone,  gyroZCalib.max);
    shapedPhysical.accelX = applyDeadzoneMaxSigned(physical.accelX, accelXCalib.deadzone, accelXCalib.max);
    shapedPhysical.accelY = applyDeadzoneMaxSigned(physical.accelY, accelYCalib.deadzone, accelYCalib.max);
    shapedPhysical.accelZ = applyDeadzoneMaxSigned(physical.accelZ, accelZCalib.deadzone, accelZCalib.max);

    // Pass 1: evaluate modifier sources → build active ModifierMask.
    ModifierMask activeMask = kModNone;
    for (size_t i = 0; i < modifierSources.size() && i < 8; ++i) {
        ComponentId mid = modifierSources[i];
        size_t      idx = static_cast<size_t>(mid);
        if (!baseLayer[idx]) continue;

        bool active = std::visit([&](const auto& c) -> bool {
            using T = std::decay_t<decltype(c)>;
            if constexpr (std::is_same_v<T, PhysicalButton> ||
                          std::is_same_v<T, PhysicalDpadDir>)
                return physPressed(mid, physical);
            if constexpr (std::is_same_v<T, PhysicalTrigger>)
                return (c.side == TriggerSide::L ? physical.triggerL : physical.triggerR) > 0.5f;
            if constexpr (std::is_same_v<T, PhysicalAnalogDir>)
                return physHalfAxis(c.slot, physical) > 0.5f;
            return false;
        }, *baseLayer[idx]);

        if (active) activeMask |= static_cast<ModifierMask>(1u << i);
    }

    // Pass 2: resolve and process all components.
    auto resolveComponent = [&](size_t idx) -> const std::optional<PhysicalComponent>& {
        if (activeMask != kModNone) {
            auto lit = modifierLayers.find(activeMask);
            if (lit != modifierLayers.end() && lit->second[idx])
                return lit->second[idx];
        }
        return baseLayer[idx];
    };

    for (size_t i = 0; i < kComponentCount; ++i) {
        const auto& opt = resolveComponent(i);
        if (!opt) continue;
        ComponentId cid = static_cast<ComponentId>(i);

        std::visit([&](const auto& c) {
            using T = std::decay_t<decltype(c)>;
            if constexpr (std::is_same_v<T, PhysicalButton>)
                c.process(physPressed(cid, physical), output, accumLeft, accumRight, accumGyro);
            else if constexpr (std::is_same_v<T, PhysicalDpadDir>)
                c.process(physPressed(cid, physical), output, accumLeft, accumRight, accumGyro);
            else if constexpr (std::is_same_v<T, PhysicalTrigger>) {
                float raw = c.side == TriggerSide::L ? physical.triggerL : physical.triggerR;
                const TriggerCalibration& tc = c.side == TriggerSide::L ? triggerLCalib : triggerRCalib;
                c.process(applyDeadzoneMax(raw, tc.deadzone, tc.max),
                          output, accumLeft, accumRight, accumGyro);
            }
            else if constexpr (std::is_same_v<T, PhysicalAnalogDir>) {
                bool isLeftSlot = c.slot == StickSlotId::LeftXPos || c.slot == StickSlotId::LeftXNeg ||
                                  c.slot == StickSlotId::LeftYPos || c.slot == StickSlotId::LeftYNeg;
                c.process(physHalfAxis(c.slot, physical), output, accumLeft, accumRight, accumGyro,
                          isLeftSlot ? leftStickCalib : rightStickCalib);
            }
            else if constexpr (std::is_same_v<T, PhysicalTouchpad>)
                c.process(physical, output, accumLeft, accumRight, accumGyro);
            else if constexpr (std::is_same_v<T, PhysicalGyro>)
                c.process(shapedPhysical, physical, gyroReplicaScale,
                          output, accumLeft, accumRight, accumGyro);
            else if constexpr (std::is_same_v<T, PhysicalAccel>)
                c.process(shapedPhysical, physical, accelReplicaScale,
                          output, accumLeft, accumRight, accumAccel);
        }, *opt);
    }

    accumLeft .flush(output.leftX,  output.leftY,  leftStickCalib);
    accumRight.flush(output.rightX, output.rightY, rightStickCalib);
    // Gyro/accel output = virtual DS4 replica of the unassigned half-axes (raw x replica scale),
    // read only by the DS4 output adapter — see the comment above PhysicalGyro.
    accumGyro .flush(output.gyroX,  output.gyroY, output.gyroZ);
    accumAccel.flush(output.accelX, output.accelY, output.accelZ);
}
