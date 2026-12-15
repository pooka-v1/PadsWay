#pragma once

#include "ViGEmOutputBase.h"
#include "Ds4ReplicaEncoder.h"
#include <chrono>

// Concrete IOutputSink adapter for the DualShock 4 / DirectInput output type.
//
// Plugs in a virtual DS4 on construction (via the base) and, on each update(),
// translates the engine's always-Xbox-shaped GamepadState into a full DS4_REPORT_EX.
// This is the Adapter that lets old games / emulators (which read DirectInput)
// and >4-pad setups see our virtual pad. Buttons are remapped by physical
// position: A->Cross, B->Circle, X->Square, Y->Triangle. Gyro, accelerometer and
// touchpad are a replica of the physical pad's unassigned ones (Ds4ReplicaEncoder.h).
class ViGEmDs4OutputAdapter : public ViGEmOutputBase {
public:
    // vid/pid: custom identity for the virtual pad.
    explicit ViGEmDs4OutputAdapter(USHORT vid, USHORT pid);

    void update(const GamepadState& state) override;

private:
    Ds4Replica::TouchTracker              m_touchTracker;
    std::chrono::steady_clock::time_point m_start = std::chrono::steady_clock::now();
    // Set once vigem_target_ds4_update_ex() is refused (ViGEmBus too old for the full report):
    // from then on the short report is sent — no motion or touch, the rest keeps working.
    bool                                  m_fullReportUnsupported = false;
    uint32_t                              m_traceCount            = 0;   // [DS4out] trace throttle
};
