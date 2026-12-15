#include "PadEngine.h"
#include "PadEngineActionHolder.h"
#include "PadEngineActionDispatch.h"
#include "Log.h"
#include "Paths.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <optional>
#include <windows.h>
#include <timeapi.h>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <string>

#include "input/HIDScanner.h"
#include "input/HIDInputSource.h"
#include "input/DeviceHub.h"
#include "input/ComponentTypes.h"  // touchAxisBeyondMax — touchpad delta mouse edge cutoff
#include "output/IOutputSink.h"
#include "output/ViGEmX360OutputAdapter.h"
#include "output/ViGEmDs4OutputAdapter.h"
#include "config/ConfigLoader.h"
#include "bots/BotLoader.h"
#include "macros/Macro.h"
#include "macros/MacroParser.h"

#pragma comment(lib, "ViGEmClient.lib")
#pragma comment(lib, "Setupapi.lib")
#pragma comment(lib, "cfgmgr32.lib")
#pragma comment(lib, "hid.lib")
#pragma comment(lib, "winmm.lib")   // timeBeginPeriod/timeEndPeriod (timer resolution, not input)


// ---------------------------------------------------------------------------
// Keyboard / mouse send helpers (sendKeyCombo/sendMouseButton) and the shared dispatch mechanics
// that call them live in PadEngineActionDispatch.h/.cpp — extracted 2026/09/16, see
// SESSION_CONTEXT.md "Refactor de codigo".
// ---------------------------------------------------------------------------

// Set a virtual button in GamepadState by short name (a/b/x/y/l1/r1/… and dpad up/down/left/right).
static void applyVirtualBtnByName(GamepadState& state, const std::string& name, bool pressed) {
    if (!pressed) return;
    if      (name == "a")      state.btnA     = true;
    else if (name == "b")      state.btnB     = true;
    else if (name == "x")      state.btnX     = true;
    else if (name == "y")      state.btnY     = true;
    else if (name == "l1")     state.btnLB    = true;
    else if (name == "r1")     state.btnRB    = true;
    else if (name == "select") state.btnBack  = true;
    else if (name == "start")  state.btnStart = true;
    else if (name == "home")   state.btnHome  = true;
    else if (name == "l3")     state.btnL3    = true;
    else if (name == "r3")     state.btnR3    = true;
    else if (name == "l4")     state.btnL4    = true;
    else if (name == "r4")     state.btnR4    = true;
    else if (name == "lp")     state.btnLP    = true;
    else if (name == "rp")     state.btnRP    = true;
    else if (name == "mute")   state.btnMute  = true;
    else if (name == "touch_btn") state.btnTouch = true;
    else if (name == "up"    || name == "dpad_up")    state.dpadUp   = true;
    else if (name == "down"  || name == "dpad_down")  state.dpadDown = true;
    else if (name == "left"  || name == "dpad_left")  state.dpadLeft = true;
    else if (name == "right" || name == "dpad_right") state.dpadRight = true;
    else if (name == "left_y_pos")  state.leftY  =  1.0f;
    else if (name == "left_y_neg")  state.leftY  = -1.0f;
    else if (name == "left_x_pos")  state.leftX  =  1.0f;
    else if (name == "left_x_neg")  state.leftX  = -1.0f;
    else if (name == "right_y_pos") state.rightY =  1.0f;
    else if (name == "right_y_neg") state.rightY = -1.0f;
    else if (name == "right_x_pos") state.rightX =  1.0f;
    else if (name == "right_x_neg") state.rightX = -1.0f;
}

// ---------------------------------------------------------------------------

static void applyBotOutput(const BotOutput& out, GamepadState& state) {
    if (out.buttons & BOT_BTN_A)          state.btnA     = true;
    if (out.buttons & BOT_BTN_B)          state.btnB     = true;
    if (out.buttons & BOT_BTN_X)          state.btnX     = true;
    if (out.buttons & BOT_BTN_Y)          state.btnY     = true;
    if (out.buttons & BOT_BTN_LB)         state.btnLB    = true;
    if (out.buttons & BOT_BTN_RB)         state.btnRB    = true;
    if (out.buttons & BOT_BTN_BACK)       state.btnBack  = true;
    if (out.buttons & BOT_BTN_START)      state.btnStart = true;
    if (out.buttons & BOT_BTN_HOME)       state.btnHome  = true;
    if (out.buttons & BOT_BTN_L3)         state.btnL3    = true;
    if (out.buttons & BOT_BTN_R3)         state.btnR3    = true;
    if (out.buttons & BOT_BTN_DPAD_UP)    state.dpadUp    = true;
    if (out.buttons & BOT_BTN_DPAD_DOWN)  state.dpadDown  = true;
    if (out.buttons & BOT_BTN_DPAD_LEFT)  state.dpadLeft  = true;
    if (out.buttons & BOT_BTN_DPAD_RIGHT) state.dpadRight = true;
    if (out.lt > 0.0f)  state.triggerL = out.lt;
    if (out.rt > 0.0f)  state.triggerR = out.rt;
    if (out.lx != 0.0f) state.leftX    = out.lx;
    if (out.ly != 0.0f) state.leftY    = out.ly;
    if (out.rx != 0.0f) state.rightX   = out.rx;
    if (out.ry != 0.0f) state.rightY   = out.ry;
}

// ---------------------------------------------------------------------------
// PadEngine
// ---------------------------------------------------------------------------

PadEngine::PadEngine(DeviceHub& deviceHub) : m_deviceHub(deviceHub) {}
PadEngine::~PadEngine() { stop(); }

void PadEngine::start() {
    if (m_running.exchange(true)) return;  // already running
    m_thread        = std::thread(&PadEngine::threadFunc,  this);
    m_monitorThread = std::thread(&PadEngine::monitorFunc, this);
}

void PadEngine::stop() {
    m_running = false;
    if (m_thread.joinable())        m_thread.join();
    if (m_monitorThread.joinable()) m_monitorThread.join();
    m_connected = false;
}

std::string PadEngine::getDevice() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_device;
}

std::string PadEngine::getStatus() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_status;
}

std::vector<DeviceCandidate> PadEngine::getCandidates() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_candidates;
}

void PadEngine::selectDevice(int index) {
    m_selectedIndex.store(index);
}

std::vector<DeviceCandidate> PadEngine::getAvailableDevices() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_availableDevices;
}

void PadEngine::requestSwitch(int index) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (index >= 0 && index < (int)m_availableDevices.size()) {
        m_switchTarget  = m_availableDevices[index];
        m_switchPending.store(true);
    }
}

DeviceCandidate PadEngine::getActiveDevice() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_activeDevice;
}

GamepadState PadEngine::getLastState() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_lastState;
}

GamepadState PadEngine::getLastVirtualState() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_lastVirtualState;
}

DWORD PadEngine::getLastRawHat() const {
    return m_lastRawHat.load();
}

std::vector<PadEvent> PadEngine::pollEvents() {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<PadEvent> out(m_eventQueue.begin(), m_eventQueue.end());
    m_eventQueue.clear();
    return out;
}

void PadEngine::pushEvent(PadEvent e) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_eventQueue.push_back(std::move(e));
    if (m_eventQueue.size() > 16)
        m_eventQueue.pop_front();
}

void PadEngine::setProfilePath(const std::string& path) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_profilePath = path;
}

std::string PadEngine::getProfilePath() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_profilePath;
}

std::vector<std::string> PadEngine::getLoadedBotNames() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_loadedBotNames;
}

std::string PadEngine::getActiveProfileName() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_activeProfileName;
}

std::string PadEngine::getActiveLayoutId() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_activeLayoutId;
}

void PadEngine::reloadConfigs() {
    try {
        auto configs = loadControllerConfigs(Paths::userData("data/controllers.json"));
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_configs = std::move(configs);
        }
        m_configsDirty.store(true);
    } catch (const std::exception& ex) {
        spdlog::warn("reloadConfigs failed: {}", ex.what());
    }
}

void PadEngine::setDevice(const std::string& s) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_device = s;
}

void PadEngine::setStatus(const std::string& s) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_status = s;
}

// ---------------------------------------------------------------------------
// Monitor thread: scans devices every ~2 s and keeps m_availableDevices fresh.
// Runs in parallel with threadFunc. Uses the same scan helpers.
// ---------------------------------------------------------------------------

void PadEngine::monitorFunc() {
    while (m_running) {
        auto hidEntries = HIDScanner::scan();

        std::vector<ControllerConfig> configs;
        uint16_t vVid = 0, vPid = 0;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            configs = m_configs;
            vVid    = m_virtualVid.load();
            vPid    = m_virtualPid.load();
        }

        std::vector<DeviceCandidate> candidates;
        for (auto& h : hidEntries) {
            if (vVid && h.vid == vVid && h.pid == vPid) continue;
            const ControllerConfig* cfg = findConfig(configs, h.vid, h.pid, h.productName);
            if (!cfg) continue;
            DeviceCandidate c;
            c.hidPath        = h.path;
            c.vid            = h.vid;
            c.pid            = h.pid;
            c.connectionType = h.connectionType;
            c.configId       = cfg->config_id;
            c.name           = h.productName.empty()
                ? ("HID " + std::to_string(h.vid) + ":" + std::to_string(h.pid))
                : h.productName;
            candidates.push_back(c);
        }

        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_availableDevices = candidates;
        }

        // Sleep 2 s in short increments so stop() is responsive
        for (int i = 0; i < 20 && m_running; ++i)
            Sleep(100);
    }
}

// ---------------------------------------------------------------------------
// Background thread: mirrors the original PadsWay.cpp main() logic.
// ---------------------------------------------------------------------------

void PadEngine::threadFunc() {
    // Raise the Windows timer resolution to 1 ms for the lifetime of this thread.
    // Without it, Sleep(8) in the forwarding loop rounds up to the OS default
    // granularity (~15.6 ms) → the loop runs at ~64 Hz instead of ~125 Hz, the
    // OS HID input buffer fills with stale reports and input lags by tenths of a
    // second. (Previously this was set only as a side effect of LightningBot's
    // thread, so removing the bot exposed the latent lag.) RAII guard so the
    // matching timeEndPeriod runs on every exit path — early return or exception.
    struct TimerResolutionGuard {
        TimerResolutionGuard()  { timeBeginPeriod(1); }
        ~TimerResolutionGuard() { timeEndPeriod(1);   }
    } timerResolutionGuard;

    m_phase.store(EnginePhase::Scanning);
    setStatus("Scanning for devices...");
    spdlog::info("=== PadsWay — device init ===");

    m_hidHide.addSelfToWhitelist();

    // --- One-time init: configs (shared with monitor thread) ---
    std::vector<ControllerConfig>    configs;
    std::vector<PhysicalController>  physCtrls;
    try {
        configs   = loadControllerConfigs(Paths::userData("data/controllers.json"));
        physCtrls = loadPhysicalControllers(Paths::userData("data/controllers.json"));
        { std::lock_guard<std::mutex> lock(m_mutex); m_configs = configs; }
    } catch (const std::exception& ex) {
        spdlog::error("Error loading config: {}", ex.what());
        setStatus(std::string("Config error: ") + ex.what());
        m_running = false;
        return;
    }

    // --- One-time init: macro library ---
    std::unordered_map<std::string, std::string> macroLibrary;
    try {
        macroLibrary = loadMacroLibrary(Paths::userData("data/macros.json"));
        if (!macroLibrary.empty())
            printf("Macro library loaded: %zu macros.\n", macroLibrary.size());
    } catch (const std::exception& ex) {
        spdlog::warn("Could not load macro library: {}", ex.what());
    }

    // --- One-time init: ViGEm (persists through device switches) ---
    VirtualPadConfig vpCfg;
    try {
        vpCfg = loadVirtualPadConfig(Paths::userData("data/virtualpad.json"));
    } catch (const std::exception& ex) {
        spdlog::warn("Could not load virtualpad.json: {} — using defaults.", ex.what());
    }
    m_outputType.store(vpCfg.outputType);

    setStatus("Connecting to ViGEm...");
    // Output port: the engine only knows IOutputSink; the concrete adapter is chosen
    // here from the configured type. Each type advertises ITS OWN VID/PID pair, and we
    // publish the active one into m_virtualVid/Pid so the scanner ignores our own
    // virtual pad. Xbox = 5650:0001; DS4 = 054C:05C4 (DualShock 4 v1, a real DS4 id that
    // ViGEm emulates natively), which doesn't clash with a physical DS4 v2 (054C:09CC).
    //
    // Persists output_type to disk, but ONLY when the engine actually applies a type (a
    // successful hot-swap, or the startup Xbox fallback). The UI no longer persists on
    // confirm, so a switch that fails to plug in can't leave a stale output_type behind.
    auto persistOutputType = [](VirtualOutputType t) {
        try { saveVirtualPadOutputType(Paths::userData("data/virtualpad.json"), t); }
        catch (...) {}
    };

    std::unique_ptr<IOutputSink> output;
    auto makeOutput = [&](VirtualOutputType type) -> std::unique_ptr<IOutputSink> {
        if (type == VirtualOutputType::DualShock) {
            spdlog::info("[PadEngine] Virtual output: DualShock 4 (DirectInput), id {:04X}:{:04X}.",
                         vpCfg.directVid, vpCfg.directPid);
            m_virtualVid.store(vpCfg.directVid);
            m_virtualPid.store(vpCfg.directPid);
            return std::make_unique<ViGEmDs4OutputAdapter>(vpCfg.directVid, vpCfg.directPid);
        }
        spdlog::info("[PadEngine] Virtual output: Xbox 360 (XInput), id {:04X}:{:04X}.",
                     vpCfg.xboxVid, vpCfg.xboxPid);
        m_virtualVid.store(vpCfg.xboxVid);
        m_virtualPid.store(vpCfg.xboxPid);
        return std::make_unique<ViGEmX360OutputAdapter>(vpCfg.xboxVid, vpCfg.xboxPid);
    };
    output = makeOutput(vpCfg.outputType);
    if (!output->isReady() && vpCfg.outputType != VirtualOutputType::Xbox) {
        // The configured type failed to plug in (transient ViGEm error, or a VID/PID the
        // driver won't enumerate). Fall back to Xbox so the engine stays alive with a
        // working virtual pad instead of dying — the user can retry the switch later.
        spdlog::warn("[PadEngine] Configured output failed to plug in; falling back to Xbox.");
        setStatus("Output failed — fell back to Xbox");
        m_outputType.store(VirtualOutputType::Xbox);
        output = makeOutput(VirtualOutputType::Xbox);
        persistOutputType(VirtualOutputType::Xbox);   // correct the file so it won't retry DS4 next boot
    }
    if (!output->isReady()) {
        spdlog::error("Aborting: could not create virtual pad.");
        setStatus("ViGEm error — is the driver installed?");
        m_running = false;
        return;
    }

    // Output-type hot-swap: recreate the ViGEm target in place. Runs on the engine
    // thread that OWNS `output`, so there is no orphan target and no data race. Any
    // game using the old virtual pad will see it disconnect and a new one appear —
    // that is why the UI warns the user to close games before switching.
    auto applyPendingOutputSwitch = [&]() {
        if (!m_outputSwitchPending.exchange(false)) return;
        VirtualOutputType newType = m_pendingOutputType.load();
        spdlog::info("[PadEngine] Hot-swapping virtual output type...");
        const VirtualOutputType prevType = m_outputType.load();
        output.reset();                 // RAII destructor calls vigem_target_remove on the old target
        output = makeOutput(newType);   // rebuilds the adapter and republishes the active VID/PID
        if (output->isReady()) {
            m_outputType.store(newType);
            persistOutputType(newType);   // only persist a switch that actually plugged in
        } else {
            // New target rejected (transient ViGEm error or a VID/PID it won't enumerate).
            // Roll back to the previous WORKING type so the user is never left without a
            // virtual pad nor stuck on "switching...".
            spdlog::error("[PadEngine] Output switch failed; rolling back to previous type.");
            setStatus("Output switch failed — kept previous type");
            output.reset();
            output = makeOutput(prevType);
        }
    };

    // preSelected: set when a hot-switch is requested; skips the scan loop on next iteration.
    DeviceCandidate preSelected;

    // Connected pads that have a config, as selectable candidates.
    auto scanCandidates = [&]() {
        std::vector<DeviceCandidate> candidates;
        for (auto& h : HIDScanner::scan()) {
            const uint16_t vVid = m_virtualVid.load(), vPid = m_virtualPid.load();
            if (vVid && h.vid == vVid && h.pid == vPid) continue;
            const ControllerConfig* c = findConfig(configs, h.vid, h.pid, h.productName);
            if (!c) {
                spdlog::debug("[Scan] No config: VID={:04X} PID={:04X} conn='{}' name='{}'",
                              h.vid, h.pid, h.connectionType, h.productName);
                continue;
            }
            DeviceCandidate dc;
            dc.hidPath        = h.path;
            dc.vid            = h.vid;
            dc.pid            = h.pid;
            dc.connectionType = h.connectionType;
            dc.configId       = c->config_id;
            dc.name           = h.productName.empty()
                ? ("HID " + std::to_string(h.vid) + ":" + std::to_string(h.pid))
                : h.productName;
            candidates.push_back(dc);
        }
        return candidates;
    };

    // The pad that was unplugged while in use (hidPath empty = none). Reconnecting takes that pad
    // back and no other: auto-selecting "the only candidate" would silently swap in another model
    // (two pads behind xinputhid are both 045E:02E0, so VID/PID can't tell them apart either).
    DeviceCandidate lostPad;
    // The lost pad among candidates: same HID path, or failing that (a USB pad replugged into
    // another port gets a new path) the only candidate with its config. Null if it isn't back.
    auto findLostPad = [&](const std::vector<DeviceCandidate>& candidates) -> const DeviceCandidate* {
        if (lostPad.hidPath.empty()) return nullptr;
        for (const auto& dc : candidates)
            if (_stricmp(dc.hidPath.c_str(), lostPad.hidPath.c_str()) == 0) return &dc;
        const DeviceCandidate* sameConfig = nullptr;
        for (const auto& dc : candidates) {
            if (dc.configId != lostPad.configId) continue;
            if (sameConfig) return nullptr;   // two pads of that model: can't tell which one it was
            sameConfig = &dc;
        }
        return sameConfig;
    };

    // Set when the user released the active pad: nothing is auto-selected (not even a lone pad, nor
    // the released one coming back) until the user picks one. Cleared by that pick.
    bool releasedByUser = false;
    // Whether two candidate lists hold the same pads (by HID path) — used to refresh the list shown
    // while waiting after a release, so pads turned on/off meanwhile appear/disappear.
    auto samePads = [](const std::vector<DeviceCandidate>& a, const std::vector<DeviceCandidate>& b) {
        if (a.size() != b.size()) return false;
        for (const auto& da : a) {
            bool found = false;
            for (const auto& db : b)
                if (_stricmp(da.hidPath.c_str(), db.hidPath.c_str()) == 0) { found = true; break; }
            if (!found) return false;
        }
        return true;
    };

    // =========================================================================
    // Outer loop — re-entered on each device switch
    // =========================================================================
    while (m_running) {
        m_switchPending.store(false);
        m_releasePending.store(false);   // a release only means something while Running

        // ── Device selection ─────────────────────────────────────────────────
        DeviceCandidate selected;

        if (preSelected.vid != 0) {
            // Hot-switch: bypass scan and go straight to configure
            selected    = preSelected;
            preSelected = {};
            spdlog::info("[Switch] Using pre-selected device: {} [VID={:04X} PID={:04X}]",
                selected.name, selected.vid, selected.pid);
        } else {
            // Normal startup scan loop
            m_phase.store(EnginePhase::Scanning);
            while (m_running && selected.vid == 0) {
                // Pick up any config updates written by the BindingWizard
                { std::lock_guard<std::mutex> lock(m_mutex); configs = m_configs; }
                applyPendingOutputSwitch();   // honour an output switch even with no device connected
                std::vector<DeviceCandidate> allCandidates = scanCandidates();

                spdlog::trace("[Scan] Candidates: {}", allCandidates.size());
                for (auto& dc : allCandidates)
                    spdlog::trace("[Candidate] VID:{:04X} PID:{:04X} '{}'", dc.vid, dc.pid, dc.name);

                if (const DeviceCandidate* back = findLostPad(allCandidates)) {
                    selected = *back;
                    lostPad  = {};
                    spdlog::info("[Reconnect] Found again: {} [VID={:04X} PID={:04X}]",
                        selected.name, selected.vid, selected.pid);
                    setStatus(std::string("Reconnected: ") + selected.name);
                    break;
                }

                if (allCandidates.empty()) {
                    setStatus(lostPad.hidPath.empty() ? "No device found — connect controller"
                                                      : "Waiting for " + lostPad.name + " to reconnect");
                    Sleep(500);
                    continue;
                }

                if (allCandidates.size() == 1 && lostPad.hidPath.empty() && !releasedByUser) {
                    selected = allCandidates[0];
                    spdlog::info("Auto-selected: {} [VID={:04X} PID={:04X}]",
                        selected.name, selected.vid, selected.pid);
                    setStatus(std::string("Auto-selected: ") + selected.name);
                } else {
                    { std::lock_guard<std::mutex> lock(m_mutex); m_candidates = allCandidates; }
                    m_selectedIndex.store(-1);
                    m_phase.store(EnginePhase::WaitingSelection);
                    if (releasedByUser)
                        setStatus("Controller released — select one in the Engine tab");
                    else
                        setStatus(lostPad.hidPath.empty()
                            ? "Multiple controllers detected — select one in the Engine tab"
                            : "Waiting for " + lostPad.name + " — or select another in the Engine tab");

                    // While a lost pad is awaited, look for it now and then: if it comes back,
                    // take it without waiting for the user to pick. After a release, rescan as well,
                    // so the list follows pads turned on/off (e.g. the released one dying).
                    ULONGLONG nextLostCheckMs = GetTickCount64() + 1000;
                    bool padsChanged = false;
                    while (m_running && m_selectedIndex.load() < 0) {
                        applyPendingOutputSwitch();
                        const bool recheck = !lostPad.hidPath.empty() || releasedByUser;
                        if (recheck && GetTickCount64() >= nextLostCheckMs) {
                            nextLostCheckMs = GetTickCount64() + 1000;
                            const std::vector<DeviceCandidate> now = scanCandidates();   // back points into it
                            if (const DeviceCandidate* back = findLostPad(now)) {
                                selected = *back;
                                break;
                            }
                            if (releasedByUser && !samePads(now, allCandidates)) {
                                padsChanged = true;
                                break;
                            }
                        }
                        Sleep(50);
                    }

                    if (!m_running) return;

                    if (padsChanged) {   // back to the top of the scan loop with a fresh list
                        m_phase.store(EnginePhase::Scanning);
                        continue;
                    }

                    if (selected.vid != 0) {   // the lost pad came back while waiting
                        lostPad = {};
                        spdlog::info("[Reconnect] Found again: {} [VID={:04X} PID={:04X}]",
                            selected.name, selected.vid, selected.pid);
                        setStatus(std::string("Reconnected: ") + selected.name);
                        break;
                    }

                    int idx = m_selectedIndex.load();
                    if (idx < 0 || idx >= (int)allCandidates.size()) {
                        m_phase.store(EnginePhase::Scanning);
                        setStatus("Invalid selection — rescanning...");
                        continue;
                    }
                    selected = allCandidates[idx];
                    lostPad  = {};   // the user chose: stop waiting for the lost one
                    releasedByUser = false;
                    spdlog::info("User selected: {} [VID={:04X} PID={:04X}]",
                        selected.name, selected.vid, selected.pid);
                }
            }
        }

        if (!m_running) break;
        m_phase.store(EnginePhase::Configuring);

        // ── Configure ────────────────────────────────────────────────────────
        { std::lock_guard<std::mutex> lock(m_mutex); m_activeDevice = selected; }

        const ControllerConfig* cfgBase = findConfigById(configs, selected.configId);
        if (!cfgBase) {
            spdlog::error("No config '{}' for VID={:04X} PID={:04X} ({}) — add to controllers.json.",
                selected.configId, selected.vid, selected.pid, selected.name);
            setStatus("No config for this device — rescanning");
            preSelected = {};
            m_phase.store(EnginePhase::Scanning);
            Sleep(2000);
            continue;  // back to scan
        }
        spdlog::info("Config loaded: {} [{}] (HID: {})", cfgBase->source_name, cfgBase->config_id,
                     selected.name);
        setDevice(selected.name);
        { std::lock_guard<std::mutex> lock(m_mutex); m_activeLayoutId = cfgBase->layout_id; }

        ControllerConfig effectiveCfg = *cfgBase;
        std::vector<std::string> activeProfileContextBots;
        {
            std::string profilePath = getProfilePath();
            if (!profilePath.empty()) {
                try {
                    GameProfile profile = loadGameProfile(profilePath);
                    effectiveCfg = applyProfile(*cfgBase, profile);
                    activeProfileContextBots = profile.context_bots;
                    { std::lock_guard<std::mutex> lock(m_mutex); m_activeProfileName = profile.profile_name; }
                    spdlog::info("Game profile '{}' applied.", profile.profile_name);
                } catch (const std::exception& ex) {
                    spdlog::warn("Could not load game profile: {}", ex.what());
                }
            } else {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_activeProfileName.clear();
            }
        }
        const ControllerConfig* cfg = &effectiveCfg;

        // The Hub owns the actual HID connection (indexed by path) — the engine just drives its
        // reads. Lets the Scanner inspect this same device without opening a second, conflicting
        // handle to it (see ARCHITECTURE.md, "DeviceHub").
        m_deviceHub.openDriven(selected.hidPath, *cfg);
        HIDInputSource* input = m_deviceHub.get(selected.hidPath);

        // Inject PhysicalController for component-system processing (P4).
        // Rebuild button layer from effectiveCfg so profile overrides are reflected.
        {
            auto it = std::find_if(physCtrls.begin(), physCtrls.end(),
                [&](const PhysicalController& pc) {
                    return pc.configId == selected.configId;
                });
            if (it != physCtrls.end()) {
                PhysicalController pc = *it;
                rebuildPhysicalControllerFromConfig(pc, effectiveCfg);
                input->setPhysicalController(pc);
                spdlog::info("PhysicalController injected for '{}'", selected.configId);
            }
        }

        if (!input->isConnected()) {
            spdlog::error("Failed to open input device — rescanning.");
            setStatus("Failed to open input device — rescanning");
            m_deviceHub.close(selected.hidPath);
            preSelected = {};
            m_phase.store(EnginePhase::Scanning);
            Sleep(1000);
            continue;
        }

        // Release the previous device from HidHide, then hide the new one
        m_hidHide.unhideDevice();
        m_hidHide.hideDevice(selected.hidPath);

        // ── Macros (re-initialised per device / profile) ─────────────────────
        // Button/dpad/touch-zone/touch-gesture/axis/gyro/accel each need the same shape of state
        // (macro/kb/mouse/bot bookkeeping, +ranges for axis/gyro/accel) — ActionHolderState<KeyT> +
        // initActionHolderState (PadEngineActionHolder.h) replace what used to be 6 separate
        // near-identical sets of maps/structs here, gyro/accel's own ImuActionState included
        // (2026/09/07 dedup, see SESSION_CONTEXT.md "Refactor de codigo", tarea 2).
        ActionHolderState<int>         buttonHolder;
        ActionHolderState<std::string> axisHolder;
        ActionHolderState<std::string> dpadHolder;
        ActionHolderState<std::string> touchZoneHolder;
        ActionHolderState<std::string> touchGestureHolder;

        // Button-only extras: rotation-lap counter for a macro bound to a button while the right
        // stick spins (see the macro tick loop below) — no other holder has this behavior, so it
        // stays outside ActionHolderState instead of forcing every holder to carry unused fields.
        std::unordered_map<int, int>   macroRotCount;
        std::unordered_map<int, float> macroLastRX;
        std::unordered_map<int, float> macroLastRY;

        // Trigger-as-source state
        float trigLPrev = 0.0f;           // previous frame physical trigger L value
        float trigRPrev = 0.0f;           // previous frame physical trigger R value
        Macro trigLMacro;                 // macro for simple triggerLAction
        Macro trigRMacro;                 // macro for simple triggerRAction
        bool  trigLMacroOk  = false;      // true = trigLMacro parsed and valid
        bool  trigRMacroOk  = false;
        bool  trigLKbPrev   = false;      // previous active state for keyboard trigger L
        bool  trigRKbPrev   = false;
        bool  trigLMousPrev = false;      // previous active state for mouse trigger L
        bool  trigRMousPrev = false;
        bool  trigLBotPrev  = false;      // previous active state for bot-toggle trigger L
        bool  trigRBotPrev  = false;
        // Ranged trigger state (indexed by range position in triggerLRanges/triggerRRanges)
        // uint8_t instead of bool to avoid std::vector<bool> proxy reference issues
        std::vector<uint8_t> trigLRangePrev;
        std::vector<uint8_t> trigRRangePrev;
        std::vector<Macro>   trigLRangeMacros;
        std::vector<Macro>   trigRRangeMacros;
        std::vector<uint8_t> trigLRangeMacroOk;
        std::vector<uint8_t> trigRRangeMacroOk;

        // Gyro/accel-as-source Macro/Keyboard/Mouse/Bot/Ranges state — same shape and same
        // ActionHolderState<std::string> as axisHolder below, driven by cfg->gyro_actions/
        // accel_actions and HIDInputSource::getActiveGyroActions()/getActiveAccelActions() instead
        // of axis_actions. Folded into ActionHolderState 2026/09/07 (was its own ImuActionState
        // type + initImuActionState()/tickImuActionState() — the original precedent this whole
        // holder-unification was generalized from; now uses the same shared type/functions as
        // every other holder, no separate copy left).
        ActionHolderState<std::string> gyroActionState;
        ActionHolderState<std::string> accelActionState;

        // ── Shared edge-triggered dispatch mechanics ──────────────────────────────
        // Every action-holder (button/dpad/axis/gyro/accel/touch zone/trigger) fires its
        // Macro/Keyboard/MouseClick/Bot through PadEngineActionDispatch instead of each
        // re-implementing the same press-edge/release-edge bookkeeping — see
        // PadEngineActionDispatch.h for the editorOpen-gating rationale and per-method contract.
        // Rebuilt per device/profile like the holders above it, since its pushEvent callback
        // closes over `this` (fine — construction is cheap and this loop iterates once per
        // device connection, not per frame).
        PadEngineActionDispatch dispatch([this](PadEvent e) { pushEvent(e); });

        // Generic per-frame tick pieces for ActionHolderState<KeyT> — shared by gyro/accel/dpad/
        // touch zone/touch gesture/axis (button keeps its own macro loop below for the rotation-lap
        // counter, but reuses these for its kb/mouse/bot part). `isActive(key)` decides whether
        // that key is "pressed" this frame — each holder passes its own predicate (bitmask check
        // for button, dpadActive/touchZoneActive/touchGestureActive, or a precomputed active-keys
        // set for axis/gyro/accel, built once per frame from HIDInputSource's getActiveXxxActions()
        // — 2026/09/07 dedup, see SESSION_CONTEXT.md tarea 2).
        auto tickHolderKbMouseBot = [&](bool editorOpen, auto& st, const auto& actions,
                                       auto&& isActive, BotLoader& botLoader) {
            for (auto& [key, prev] : st.kbPrev)
                dispatch.keyboard(editorOpen, isActive(key), prev, actions.at(key).keys);
            for (auto& [key, prev] : st.mousePrev)
                dispatch.mouse(editorOpen, isActive(key), prev, actions.at(key).mouseButton);
            for (auto& [key, prev] : st.botPrev)
                dispatch.bot(editorOpen, isActive(key), prev, st.botNames.at(key), botLoader);
        };

        // Macro tick, dispatch+tick fused in one loop — for holders with no extra per-macro
        // bookkeeping (gyro/accel/dpad/touch zone/touch gesture/axis). The button holder keeps its
        // own separate two-pass macro loop instead (see the rotation-lap counter below).
        auto tickHolderMacros = [&](bool editorOpen, auto& st, auto&& isActive,
                                    const char* logTag, GamepadState& state) {
            for (auto& [key, macro] : st.macros) {
                bool active = isActive(key);
                bool& prev  = st.macroPrev[key];
                if (dispatch.macro(editorOpen, macro, active, prev)) {
                    if (macro.isActive())
                        spdlog::info("[MACRO][{}] '{}' ON", logTag, st.macroNames[key]);
                    pushEvent({ PadEventType::MacroToggle, st.macroNames[key], macro.isActive() });
                }
                macro.tick(state);
            }
        };

        // Ranges tick — shared by axis and gyro/accel (dpad/touch zone/touch gesture never have
        // Ranges — ButtonActionType has no such variant, see PadEngineActionHolder.h).
        auto tickHolderRanges = [&](bool editorOpen, auto& st,
                                    const std::unordered_map<std::string, ButtonAction>& activeRangeActions,
                                    GamepadState& state, BotLoader& botLoader) {
            for (auto& [key, prev] : st.rangePrev)
                dispatch.rangeAction(editorOpen, key, prev, activeRangeActions,
                                     st.rangeMacros, st.rangeMacroOk, state, botLoader);
            for (auto& [mkey, macro] : st.rangeMacros)
                macro.tick(state);
        };

        // Field accessors for initActionHolderState — ButtonAction's macro/bot name field is
        // `.name`, HalfAxisAction's is `.target` (see PadEngineActionHolder.h).
        auto buttonNameField = [](const ButtonAction& a) -> const std::string& { return a.name; };
        auto axisNameField   = [](const HalfAxisAction& a) -> const std::string& { return a.target; };

        auto initMacros = [&]() {
            initActionHolderState(buttonHolder,       cfg->buttons,            macroLibrary, buttonNameField, "button");
            initActionHolderState(dpadHolder,         cfg->dpadActions,        macroLibrary, buttonNameField, "dpad");
            initActionHolderState(touchZoneHolder,    cfg->touchZoneActions,   macroLibrary, buttonNameField, "touch zone");
            initActionHolderState(touchGestureHolder, cfg->touchGestureActions, macroLibrary, buttonNameField, "gesture");
            initActionHolderState(axisHolder,         cfg->axis_actions,      macroLibrary, axisNameField,   "axis direction");

            macroRotCount.clear(); macroLastRX.clear(); macroLastRY.clear();
            for (const auto& [bit, macro] : buttonHolder.macros) {
                macroRotCount[bit] = 0; macroLastRX[bit] = 0.0f; macroLastRY[bit] = 0.0f;
            }

            // Trigger-as-source state reset
            trigLPrev = trigRPrev = 0.0f;
            trigLKbPrev = trigRKbPrev = trigLMousPrev = trigRMousPrev = false;
            trigLBotPrev = trigRBotPrev = false;
            trigLMacroOk = trigRMacroOk = false;
            // Simple trigger macros
            auto initTrigMacro = [&](const ButtonAction& act, Macro& mac, bool& ok) {
                ok = false;
                if (act.type != ButtonActionType::Macro) return;
                std::string execution = act.execution;
                if (execution.empty()) {
                    auto it = macroLibrary.find(act.name);
                    if (it == macroLibrary.end()) {
                        spdlog::warn("Macro '{}' (trigger) not found in library.", act.name);
                        return;
                    }
                    execution = it->second;
                }
                try {
                    MacroParser::parse(execution, mac);
                    ok = true;
                    spdlog::info("Macro '{}' assigned to trigger.", act.name);
                } catch (const std::exception& ex) {
                    spdlog::error("Error parsing trigger macro '{}': {}", act.name, ex.what());
                }
            };
            if (cfg->triggerLHasAction) initTrigMacro(cfg->triggerLAction, trigLMacro, trigLMacroOk);
            if (cfg->triggerRHasAction) initTrigMacro(cfg->triggerRAction, trigRMacro, trigRMacroOk);
            // Ranged trigger macros
            auto initRangeMacros = [&](const std::vector<TriggerRange>& ranges,
                                       std::vector<Macro>& macs, std::vector<uint8_t>& ok,
                                       std::vector<uint8_t>& prev) {
                macs.clear(); ok.clear(); prev.clear();
                for (const auto& r : ranges) {
                    prev.push_back(0);
                    if (r.action.type == ButtonActionType::Macro) {
                        auto it = macroLibrary.find(r.action.name);
                        if (it != macroLibrary.end()) {
                            Macro m;
                            try {
                                MacroParser::parse(it->second, m);
                                macs.push_back(std::move(m));
                                ok.push_back(1);
                                continue;
                            } catch (...) {}
                        }
                    }
                    macs.push_back({});
                    ok.push_back(0);
                }
            };
            initRangeMacros(cfg->triggerLRanges, trigLRangeMacros, trigLRangeMacroOk, trigLRangePrev);
            initRangeMacros(cfg->triggerRRanges, trigRRangeMacros, trigRRangeMacroOk, trigRRangePrev);

            initActionHolderState(gyroActionState,  cfg->gyro_actions,  macroLibrary, axisNameField, "gyro direction");
            initActionHolderState(accelActionState, cfg->accel_actions, macroLibrary, axisNameField, "accel direction");
        };
        initMacros();

        BotLoader botLoader;
        botLoader.scan("data/bots");
        {
            std::vector<std::string> names;
            for (const auto& b : botLoader.bots()) names.push_back(b->name);
            std::lock_guard<std::mutex> lock(m_mutex);
            m_loadedBotNames = std::move(names);
        }
        for (const auto& bname : cfgBase->context_bots) {
            if (auto* b = botLoader.find(bname)) {
                b->start();
                spdlog::info("[BOT] Context bot '{}' started (device).", bname);
                pushEvent({ PadEventType::BotToggle, bname, true });
            } else {
                spdlog::warn("[BOT] Context bot '{}' not loaded.", bname);
            }
        }
        for (const auto& bname : activeProfileContextBots) {
            if (auto* b = botLoader.find(bname)) {
                b->start();
                spdlog::info("[BOT] Context bot '{}' started (profile init).", bname);
                pushEvent({ PadEventType::BotToggle, bname, true });
            }
        }
        std::string currentProfilePath = getProfilePath();

        // ── Main run loop ─────────────────────────────────────────────────────
        setStatus("Running");
        m_connected = true;
        m_phase.store(EnginePhase::Running);
        spdlog::info("Forwarding input. Close the window to exit.");

    GamepadState state;
    bool         mouseWasMoving    = false;
    float        mouseAccumX       = 0.0f;
    float        mouseAccumY       = 0.0f;
    auto         lastMouseFrame    = std::chrono::steady_clock::now();
    bool         lostDevice        = false;  // set when device disconnects unexpectedly
    int          reconnectTries    = 0;

    while (m_running && !m_switchPending.load() && !m_releasePending.load()) {
        applyPendingOutputSwitch();   // recreate the virtual target if the UI asked to
        // Profile hot-swap: detect change or explicit reload request.
        std::string newProfile = getProfilePath();
        if (newProfile != currentProfilePath || m_profileDirty.exchange(false)) {
            currentProfilePath = newProfile;
            effectiveCfg = *cfgBase;
            activeProfileContextBots.clear();
            if (!currentProfilePath.empty()) {
                try {
                    GameProfile profile = loadGameProfile(currentProfilePath);
                    effectiveCfg = applyProfile(*cfgBase, profile);
                    activeProfileContextBots = profile.context_bots;
                    { std::lock_guard<std::mutex> lock(m_mutex); m_activeProfileName = profile.profile_name; }
                    spdlog::info("Game profile '{}' applied (hot-swap).", profile.profile_name);
                } catch (const std::exception& ex) {
                    spdlog::warn("Could not apply game profile: {}", ex.what());
                }
            } else {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_activeProfileName.clear();
            }
            input->setConfig(*cfg);   // cfg == &effectiveCfg, now updated
            // Rebuild PhysicalController button layer to reflect profile's type overrides.
            {
                auto it = std::find_if(physCtrls.begin(), physCtrls.end(),
                    [&](const PhysicalController& pc) {
                        return pc.configId == selected.configId;
                    });
                if (it != physCtrls.end()) {
                    PhysicalController pc = *it;
                    rebuildPhysicalControllerFromConfig(pc, effectiveCfg);
                    input->setPhysicalController(pc);
                }
            }
            botLoader.stopAll();
            for (const auto& bname : cfgBase->context_bots) {
                if (auto* b = botLoader.find(bname)) {
                    b->start();
                    pushEvent({ PadEventType::BotToggle, bname, true });
                }
            }
            for (const auto& bname : activeProfileContextBots) {
                if (auto* b = botLoader.find(bname)) {
                    b->start();
                    pushEvent({ PadEventType::BotToggle, bname, true });
                }
            }
            mouseAccumX = 0.0f;
            mouseAccumY = 0.0f;
            initMacros();
        }

        // Macro library hot-reload: pick up macros.json changes saved by the macro manager.
        if (m_macroLibDirty.exchange(false)) {
            try {
                macroLibrary = loadMacroLibrary(Paths::userData("data/macros.json"));
                spdlog::info("Macro library reloaded: {} macros.", macroLibrary.size());
            } catch (const std::exception& ex) {
                spdlog::warn("Macro library reload failed: {}", ex.what());
            }
            initMacros();
        }

        // Button-mapping hot-reload: pick up controllers.json changes saved by the mapping editor.
        if (m_configsDirty.exchange(false)) {
            { std::lock_guard<std::mutex> lock(m_mutex); configs = m_configs; }
            // The entry the pad belongs to can change under it: the wizard's "Separar este mando"
            // moves its id to a new entry. Re-identify it the way the scan did (selected.name is the
            // HID product name it was scanned with); the Mapeador and calibration follow
            // m_activeDevice.configId, so they switch to the new entry too.
            if (const ControllerConfig* owner = findConfig(configs, selected.vid, selected.pid, selected.name);
                owner && owner->config_id != selected.configId) {
                spdlog::info("Active pad moved from config '{}' to '{}'", selected.configId, owner->config_id);
                selected.configId = owner->config_id;
                std::lock_guard<std::mutex> lock(m_mutex);
                m_activeDevice.configId = selected.configId;
                m_activeLayoutId        = owner->layout_id;
            }
            // cfgBase pointed into the old configs — re-find it in the refreshed copy.
            cfgBase = findConfigById(configs, selected.configId);
            if (cfgBase) {
                effectiveCfg = *cfgBase;
                if (!currentProfilePath.empty()) {
                    try {
                        GameProfile profile = loadGameProfile(currentProfilePath);
                        effectiveCfg = applyProfile(*cfgBase, profile);
                    } catch (...) {}
                }
                input->setConfig(*cfg);  // push updated button map to active input source
                initMacros();            // re-init KB/mouse edge state + re-parse macros

                // Re-inject PhysicalController so the component system picks up mapping changes.
                try {
                    physCtrls = loadPhysicalControllers(Paths::userData("data/controllers.json"));
                    auto it = std::find_if(physCtrls.begin(), physCtrls.end(),
                        [&](const PhysicalController& pc) {
                            return pc.configId == selected.configId;
                        });
                    if (it != physCtrls.end()) {
                        PhysicalController pc = *it;
                        rebuildPhysicalControllerFromConfig(pc, effectiveCfg);
                        input->setPhysicalController(pc);
                    }
                } catch (const std::exception& ex) {
                    spdlog::warn("PhysicalController hot-reload failed: {}", ex.what());
                }
            }
        }


        if (!input->isConnected()) {
            if (m_connected) {
                spdlog::warn("[{}] disconnected. Reconnecting...", cfg->source_name);
                m_connected = false;
                { std::lock_guard<std::mutex> lock(m_mutex); m_activeLayoutId.clear(); }
                setStatus("Device disconnected — reconnecting...");
            }
            if (++reconnectTries <= 3) {
                Sleep(500);
                continue;
            }
            lostDevice = true;
            reconnectTries = 0;
            break;
        }
        reconnectTries = 0;

        if (!m_connected) {
            m_connected = true;
            setStatus("Running");
        }

        if (m_deviceHub.read(selected.hidPath, state)) {
            DWORD btns = input->getLastButtonMask();
            m_lastRawHat.store(input->getLastRawHat());
            { std::lock_guard<std::mutex> lock(m_mutex); m_lastState = input->getPhysicalState(); }
            const bool editorOpen = m_editorOpen.load();
            // Bot and macro toggle detection uses the button mask from the read just performed

            auto buttonActive = [&](int bit) -> bool { return (btns & (1u << (bit - 1))) != 0; };

            for (auto& [bit, botName] : buttonHolder.botNames) {
                bool  pressed = buttonActive(bit);
                bool& prev    = buttonHolder.botPrev[bit];
                dispatch.bot(editorOpen, pressed, prev, botName, botLoader);
            }

            for (auto& [bit, macro] : buttonHolder.macros) {
                bool pressed = buttonActive(bit);
                bool& prev   = buttonHolder.macroPrev[bit];
                if (dispatch.macro(editorOpen, macro, pressed, prev)) {
                    if (macro.isActive()) {
                        macroRotCount[bit] = 0;
                        macroLastRX[bit]   = 0.0f;
                        macroLastRY[bit]   = 0.0f;
                    }
                    spdlog::info("[MACRO][{}] '{}' {}", GetTickCount64(), buttonHolder.macroNames[bit],
                           macro.isActive() ? "ON" : "OFF");
                    pushEvent({ PadEventType::MacroToggle, buttonHolder.macroNames[bit], macro.isActive() });
                }
            }

            for (auto& botInst : botLoader.bots()) {
                if (!botInst->isActive()) continue;
                BotOutput out{};
                out.version = BOT_API_VERSION;
                if (botInst->tick(&out))
                    applyBotOutput(out, state);
            }

            for (auto& [bit, macro] : buttonHolder.macros) {
                bool wasActive = macro.isActive();
                macro.tick(state);

                if (macro.isActive()
                    && (state.rightX != macroLastRX[bit] || state.rightY != macroLastRY[bit])) {
                    bool atNorth    = (fabsf(state.rightX) < 0.1f && state.rightY > 0.9f);
                    bool wasAtNorth = (fabsf(macroLastRX[bit]) < 0.1f && macroLastRY[bit] > 0.9f);
                    if (atNorth && !wasAtNorth) {
                        macroRotCount[bit]++;
                        spdlog::debug("[MACRO][{}] '{}' lap={}", GetTickCount64(), buttonHolder.macroNames[bit], macroRotCount[bit]);
                    }
                    macroLastRX[bit] = state.rightX;
                    macroLastRY[bit] = state.rightY;
                }

                if (wasActive && !macro.isActive()) {
                    spdlog::info("[MACRO][{}] '{}' AUTO-OFF (laps: {})", GetTickCount64(), buttonHolder.macroNames[bit], macroRotCount[bit]);
                    pushEvent({ PadEventType::MacroToggle, buttonHolder.macroNames[bit], false });
                }
            }

            // --- Keyboard actions (edge-triggered) ---
            for (auto& [bit, prev] : buttonHolder.kbPrev) {
                bool pressed = buttonActive(bit);
                int edge = dispatch.keyboard(editorOpen, pressed, prev, cfg->buttons.at(bit).keys);
                if (edge == 1)  spdlog::debug("[KB] button {} down", bit);
                if (edge == -1) spdlog::debug("[KB] button {} up", bit);
            }

            // --- Mouse click actions (edge-triggered) ---
            for (auto& [bit, prev] : buttonHolder.mousePrev) {
                bool pressed = buttonActive(bit);
                int edge = dispatch.mouse(editorOpen, pressed, prev, cfg->buttons.at(bit).mouseButton);
                if (edge != 0) spdlog::debug("[MOUSE] button {} {}", bit, edge > 0 ? "down" : "up");
            }

            // --- Axis-direction Macro / Keyboard / Mouse / Bot / Ranges (edge-triggered) ---
            {
                auto activeAA = input->getActiveAxisActions();
                std::unordered_set<std::string> activeAASet(activeAA.begin(), activeAA.end());
                auto axisActive = [&](const std::string& key) -> bool { return activeAASet.count(key) > 0; };

                tickHolderMacros(editorOpen, axisHolder, axisActive, "AXIS", state);
                tickHolderKbMouseBot(editorOpen, axisHolder, cfg->axis_actions, axisActive, botLoader);
                tickHolderRanges(editorOpen, axisHolder, input->getActiveAxisRangeActions(), state, botLoader);
            }

            // --- Gyro/Accel-as-source Macro / Keyboard / Mouse / Bot (edge-triggered) ---
            // Same shape as the axis-direction block above, but for gyro/accel used as the
            // *source* of a Keyboard/Macro/MouseClick/Bot assignment. PhysicalGyro/PhysicalAccel
            // (Component System) only resolve VirtualButton/Dpad/Trigger/StickSlot/MouseMove
            // targets into GamepadState directly; these marker targets need picking up here.
            {
                auto activeGyro = input->getActiveGyroActions();
                std::unordered_set<std::string> activeGyroSet(activeGyro.begin(), activeGyro.end());
                auto gyroActive = [&](const std::string& key) -> bool { return activeGyroSet.count(key) > 0; };

                tickHolderMacros(editorOpen, gyroActionState, gyroActive, "IMU", state);
                tickHolderKbMouseBot(editorOpen, gyroActionState, cfg->gyro_actions, gyroActive, botLoader);
                tickHolderRanges(editorOpen, gyroActionState, input->getActiveGyroRangeActions(), state, botLoader);
            }
            {
                auto activeAccel = input->getActiveAccelActions();
                std::unordered_set<std::string> activeAccelSet(activeAccel.begin(), activeAccel.end());
                auto accelActive = [&](const std::string& key) -> bool { return activeAccelSet.count(key) > 0; };

                tickHolderMacros(editorOpen, accelActionState, accelActive, "IMU", state);
                tickHolderKbMouseBot(editorOpen, accelActionState, cfg->accel_actions, accelActive, botLoader);
                tickHolderRanges(editorOpen, accelActionState, input->getActiveAccelRangeActions(), state, botLoader);
            }

            // --- Dpad H5 actions (Macro / Keyboard / Mouse, edge-triggered) ---
            // Helper: get dpad active state by direction string.
            // Reads PHYSICAL state so axis_action virtual dpad outputs don't trigger
            // dpadActions (which are meant for physical dpad remapping only).
            auto dpadActive = [&](const std::string& dir) -> bool {
                const GamepadState& phys = input->getPhysicalState();
                if (dir == "up")    return phys.dpadUp;
                if (dir == "down")  return phys.dpadDown;
                if (dir == "left")  return phys.dpadLeft;
                if (dir == "right") return phys.dpadRight;
                return false;
            };
            // Consumes the raw dpad flag for `dir` once a remap on it fires, so it doesn't also
            // pass through as a plain dpad press to the virtual output.
            auto consumeDpadDir = [&](const std::string& dir) {
                if (dir == "up")    state.dpadUp    = false;
                if (dir == "down")  state.dpadDown  = false;
                if (dir == "left")  state.dpadLeft  = false;
                if (dir == "right") state.dpadRight = false;
            };
            tickHolderMacros(editorOpen, dpadHolder, dpadActive, "DPAD", state);
            tickHolderKbMouseBot(editorOpen, dpadHolder, cfg->dpadActions, dpadActive, botLoader);
            // consumeDpadDir: called once per active key across all 4 action types, same as before
            // (order doesn't matter — it only reads dpadActive()/m_physicalState, not `state`).
            for (const auto& [dir, macro]   : dpadHolder.macros)    if (dpadActive(dir)) consumeDpadDir(dir);
            for (const auto& [dir, prev]    : dpadHolder.kbPrev)    if (dpadActive(dir)) consumeDpadDir(dir);
            for (const auto& [dir, prev]    : dpadHolder.mousePrev) if (dpadActive(dir)) consumeDpadDir(dir);
            for (const auto& [dir, prev]    : dpadHolder.botPrev)   if (dpadActive(dir)) consumeDpadDir(dir);
            // Dpad direction → virtual trigger (L2/R2)
            for (const auto& [dir, action] : cfg->dpadActions) {
                if (action.type != ButtonActionType::Trigger) continue;
                bool active = dpadActive(dir);
                if (active) {
                    if      (action.target == "l2") state.triggerL = 1.0f;
                    else if (action.target == "r2") state.triggerR = 1.0f;
                    consumeDpadDir(dir);
                }
            }

            // --- Touchpad Zonas actions (Macro / Keyboard / Mouse / Bot / VirtualButton / Trigger,
            // edge-triggered where it applies) ---
            // Reads `state`, not physical, unlike dpadActive above: activeTouchZone1/2 is itself
            // the Component System's output (PhysicalTouchpad::process() resolves the hit-test
            // straight into GamepadState), not something a downstream remap could have touched.
            // Either finger can drive its own region independently (e.g. two-finger chords on
            // split-lr-2), so a region counts as active if ANY finger currently sits in it.
            auto touchZoneActive = [&](const std::string& regionId) -> bool {
                return state.activeTouchZone1 == regionId || state.activeTouchZone2 == regionId;
            };
            tickHolderMacros(editorOpen, touchZoneHolder, touchZoneActive, "TOUCHZONE", state);
            tickHolderKbMouseBot(editorOpen, touchZoneHolder, cfg->touchZoneActions, touchZoneActive, botLoader);
            // VirtualButton/Trigger: level-based, no prev-state (applyVirtualBtnByName only ever
            // sets true — same OR-latch every other button source relies on; a plain trigger
            // level matches the dpad-as-trigger block above).
            for (const auto& [regionId, action] : cfg->touchZoneActions) {
                if (action.type != ButtonActionType::VirtualButton) continue;
                if (touchZoneActive(regionId)) applyVirtualBtnByName(state, action.name, true);
            }
            for (const auto& [regionId, action] : cfg->touchZoneActions) {
                if (action.type != ButtonActionType::Trigger) continue;
                if (!touchZoneActive(regionId)) continue;
                if      (action.target == "l2") state.triggerL = 1.0f;
                else if (action.target == "r2") state.triggerR = 1.0f;
            }

            // --- Touchpad Movimiento (Gestos) actions — same vocabulary/dispatch shape as Zonas
            // above, but "active" means state.touchGestureFired == gestureId THIS frame only (a
            // 1-frame pulse — see TouchGestures.h/HIDInputSource::classifyTouchRelease), not "a
            // finger is currently sitting here". The shared edge-triggered lambdas below turn that
            // single true frame into a press+release pulse on their own, exactly like a very quick
            // button tap — no new dispatch mechanism needed. All 14 gestures, twist included,
            // populate touchGestureActions/touchGestureFired the same way (see ARCHITECTURE.md
            // "Movimiento").
            // Gated on surfaceMode, same as activeTouchZone1/2 is gated in ComponentTypes.cpp —
            // HIDInputSource classifies gestures unconditionally regardless of surfaceMode (kept
            // that way so the Mapeador's H9 gesture picker keeps working while live-editing an
            // unsaved mode switch), so without this check a swipe that also happens to resolve to
            // a valid gesture fires its gesture action ALONGSIDE the Zonas action while in Zones
            // mode (found 2026/08/26 with real hardware).
            auto touchGestureActive = [&](const std::string& gestureId) -> bool {
                return cfg->touchpad.surfaceMode == TouchpadSurfaceMode::Gesture &&
                       state.touchGestureFired == gestureId;
            };
            tickHolderMacros(editorOpen, touchGestureHolder, touchGestureActive, "GESTURE", state);
            tickHolderKbMouseBot(editorOpen, touchGestureHolder, cfg->touchGestureActions, touchGestureActive, botLoader);
            for (const auto& [gestureId, action] : cfg->touchGestureActions) {
                if (action.type != ButtonActionType::VirtualButton) continue;
                if (touchGestureActive(gestureId)) applyVirtualBtnByName(state, action.name, true);
            }
            for (const auto& [gestureId, action] : cfg->touchGestureActions) {
                if (action.type != ButtonActionType::Trigger) continue;
                if (!touchGestureActive(gestureId)) continue;
                if      (action.target == "l2") state.triggerL = 1.0f;
                else if (action.target == "r2") state.triggerR = 1.0f;
            }

            // --- Trigger-as-source actions ---
            constexpr float kTrigActThresh = 0.1f;  // activation threshold for digital targets
            // Helper: apply a single ButtonAction driven by a float trigger value.
            // physVal is the raw physical trigger value [0..1].
            // prevActive is the per-action edge-detect flag (modified in place).
            // After the call, the source trigger value in state has been cleared; a cross-passthrough
            // value is left in crossToL/crossToR, applied once both triggers are done.
            float crossToL = 0.0f;
            float crossToR = 0.0f;
            auto applyTrigAct = [&](float physVal, const ButtonAction& act,
                                     bool& kbPrev, bool& mousPrev, Macro& mac, bool macOk,
                                     bool& botPrev, float& srcTrig) {
                bool active = (physVal > kTrigActThresh);
                switch (act.type) {
                case ButtonActionType::TriggerPassthrough: {
                    // Cross-passthrough only: only consume source when routing to the OTHER trigger.
                    // Same-trigger (R2→R2 or L2→L2) = identity, leave srcTrig untouched.
                    // The routed value is written later (crossToL/crossToR), once both triggers
                    // have consumed their own source — otherwise R2's action would wipe the value
                    // L2 just routed into it (L2<->R2 swap, L2->R2 + R2->keyboard...).
                    bool srcIsR2 = (&srcTrig == &state.triggerR);
                    if (act.target == "r2" && !srcIsR2) {
                        crossToR = physVal;
                        srcTrig = 0.0f;  // consume L2
                    } else if (act.target == "l2" && srcIsR2) {
                        crossToL = physVal;
                        srcTrig = 0.0f;  // consume R2
                    }
                    // same-trigger: no-op, value passes through unchanged
                    break;
                }
                case ButtonActionType::VirtualButton:
                    applyVirtualBtnByName(state, act.name, active);
                    srcTrig = 0.0f;
                    break;
                case ButtonActionType::Keyboard:
                    dispatch.keyboard(editorOpen, active, kbPrev, act.keys);
                    srcTrig = 0.0f;
                    break;
                case ButtonActionType::MouseClick:
                    dispatch.mouse(editorOpen, active, mousPrev, act.mouseButton);
                    srcTrig = 0.0f;
                    break;
                case ButtonActionType::Macro:
                    // Reuses kbPrev as macroPrev for trigger sources (mutually exclusive with the
                    // Keyboard case above by construction — act.type is one or the other).
                    if (macOk) {
                        if (dispatch.macro(editorOpen, mac, active, kbPrev) && mac.isActive())
                            pushEvent({ PadEventType::MacroToggle, act.name, true });
                        if (mac.isActive()) mac.tick(state);
                    } else {
                        kbPrev = active;
                    }
                    srcTrig = 0.0f;
                    break;
                case ButtonActionType::Bot:
                    dispatch.bot(editorOpen, active, botPrev, act.name, botLoader);
                    srcTrig = 0.0f;
                    break;
                default: break;
                }
            };

            // Simple trigger actions.
            // Track cross-passthrough: if L2 was routed to R2 (or R2 to L2), skip the
            // destination's own trigger_actions so the analog value reaches ViGEm unmodified.
            bool trigLWasCrossTarget = false;
            bool trigRWasCrossTarget = false;

            // VirtualButton targets are already resolved by the Component System
            // (PhysicalTrigger::process, using the real physical trigger value) — only the
            // remaining types (marker targets + TriggerPassthrough, which the Component System
            // can't fully express) need picking up here.
            if (cfg->triggerLHasAction && cfg->triggerLRanges.empty() &&
                cfg->triggerLAction.type != ButtonActionType::VirtualButton) {
                const auto& lAct = cfg->triggerLAction;
                // Always read the raw physical trigger value, never `state.triggerL` — by this
                // point in the frame it may already carry contributions from unrelated sources
                // (analog stick, dpad, touch zone/gesture) that also target the virtual trigger.
                // Same invariant as dpadActive(): physical -> virtual, never the other way around.
                float physL = input->getPhysicalState().triggerL;
                applyTrigAct(physL, lAct,
                             trigLKbPrev, trigLMousPrev, trigLMacro, trigLMacroOk,
                             trigLBotPrev, state.triggerL);
                if (lAct.type == ButtonActionType::TriggerPassthrough &&
                    lAct.target == "r2" && physL > 0.0f)
                    trigRWasCrossTarget = true;
            }
            if (cfg->triggerRHasAction && cfg->triggerRRanges.empty() &&
                cfg->triggerRAction.type != ButtonActionType::VirtualButton) {
                const auto& rAct = cfg->triggerRAction;
                float physR = input->getPhysicalState().triggerR;
                applyTrigAct(physR, rAct,
                             trigRKbPrev, trigRMousPrev, trigRMacro, trigRMacroOk,
                             trigRBotPrev, state.triggerR);
                if (rAct.type == ButtonActionType::TriggerPassthrough &&
                    rAct.target == "l2" && physR > 0.0f)
                    trigLWasCrossTarget = true;
            }
            if (crossToL > state.triggerL) state.triggerL = crossToL;
            if (crossToR > state.triggerR) state.triggerR = crossToR;

            // Ranged trigger actions (overrides simple when non-empty).
            // Skipped for triggers that received a cross-passthrough value.
            auto applyTrigRanges = [&](float physVal,
                                        const std::vector<TriggerRange>& ranges,
                                        std::vector<uint8_t>& rangePrev,
                                        std::vector<Macro>& rangeMacs,
                                        std::vector<uint8_t>& rangeMacOk,
                                        float& srcTrig) {
                if (ranges.empty()) return;
                srcTrig = 0.0f;  // trigger no longer outputs analog value
                for (size_t i = 0; i < ranges.size(); ++i) {
                    const TriggerRange& r = ranges[i];
                    bool active = (physVal >= r.from && physVal <= r.to);
                    uint8_t& prev = rangePrev[i];
                    if (!r.hasAction) { prev = active; continue; }
                    const ButtonAction& act = r.action;
                    if (editorOpen) {
                        // Suppressed while the mapping editor is open — bail before touching
                        // `prev` (not after dispatching) so a range entered/left mid-edit is still
                        // caught correctly once the editor closes, same reasoning as the
                        // PadEngineActionDispatch calls above. An already-running macro still
                        // ticks though (so it finishes/keeps playing out instead of freezing
                        // mid-sequence), matching every other block — its state mutations just
                        // don't reach output while editorOpen (see output->update() below).
                        if (act.type == ButtonActionType::Macro &&
                            i < rangeMacs.size() && rangeMacOk[i] && rangeMacs[i].isActive())
                            rangeMacs[i].tick(state);
                        continue;
                    }
                    switch (act.type) {
                    case ButtonActionType::VirtualButton:
                        applyVirtualBtnByName(state, act.name, active);
                        break;
                    case ButtonActionType::Keyboard:
                        if (active != (prev != 0)) {
                            sendKeyCombo(act.keys, active);
                            if (active) {
                                std::string combo;
                                for (const auto& k : act.keys) { if (!combo.empty()) combo += '+'; combo += k; }
                                pushEvent({ PadEventType::KeyboardAction, combo, true });
                            }
                        }
                        break;
                    case ButtonActionType::MouseClick:
                        if (active != (prev != 0)) {
                            sendMouseButton(act.mouseButton, active);
                            if (active) pushEvent({ PadEventType::MouseAction, act.mouseButton + " click", true });
                        }
                        break;
                    case ButtonActionType::Macro:
                        if (active && !prev && i < rangeMacs.size() && rangeMacOk[i]) {
                            if (rangeMacs[i].getMode() == MacroRepeatMode::UntilRelease) rangeMacs[i].start();
                            else rangeMacs[i].toggle();
                            if (rangeMacs[i].isActive()) pushEvent({ PadEventType::MacroToggle, act.name, true });
                        } else if (!active && prev && i < rangeMacs.size() && rangeMacOk[i]) {
                            if (rangeMacs[i].getMode() == MacroRepeatMode::UntilRelease) rangeMacs[i].stop();
                        }
                        if (i < rangeMacs.size() && rangeMacOk[i] && rangeMacs[i].isActive())
                            rangeMacs[i].tick(state);
                        break;
                    case ButtonActionType::Bot:
                        if (active && !prev) {
                            if (auto* b = botLoader.find(act.name)) {
                                b->toggle();
                                spdlog::info("[BOT] '{}' {}", act.name, b->isActive() ? "ON" : "OFF");
                                pushEvent({ PadEventType::BotToggle, act.name, b->isActive() });
                            } else {
                                spdlog::warn("[BOT] '{}' not loaded.", act.name);
                            }
                        }
                        break;
                    default: break;
                    }
                    prev = active;
                }
            };
            if (!trigLWasCrossTarget) {
                float physL = input->getPhysicalState().triggerL;
                applyTrigRanges(physL, cfg->triggerLRanges,
                                trigLRangePrev, trigLRangeMacros, trigLRangeMacroOk, state.triggerL);
            }
            if (!trigRWasCrossTarget) {
                float physR = input->getPhysicalState().triggerR;
                applyTrigRanges(physR, cfg->triggerRRanges,
                                trigRRangePrev, trigRRangeMacros, trigRRangeMacroOk, state.triggerR);
            }

            trigLPrev = state.triggerL;
            trigRPrev = state.triggerR;

            // --- Mouse movement (continuous, sub-pixel accumulator) ---
            // state.mouseX/Y is a velocity in px/s (MouseMove actions already applied their speed);
            // pixels this frame = velocity * real elapsed time, so the cursor speed does not depend
            // on the pad's report rate. No dead zone here: each source's calibration owns it.
            // dt is capped so a stall (debugger, profile swap, slow frame) can't fling the cursor.
            constexpr float kMaxMouseFrameSeconds = 0.05f;
            const auto mouseFrameNow = std::chrono::steady_clock::now();
            float mouseDt = std::chrono::duration<float>(mouseFrameNow - lastMouseFrame).count();
            lastMouseFrame = mouseFrameNow;
            if (mouseDt > kMaxMouseFrameSeconds) mouseDt = kMaxMouseFrameSeconds;
            float mx =  state.mouseX;
            float my = -state.mouseY;
            bool mouseIsMoving = (mx != 0.0f || my != 0.0f);
            if (mouseIsMoving && !mouseWasMoving)
                pushEvent({ PadEventType::MouseAction, "move", true });
            mouseWasMoving = mouseIsMoving;
            if (mouseIsMoving) {
                mouseAccumX += mx * mouseDt;
                mouseAccumY += my * mouseDt;
                LONG dx = static_cast<LONG>(mouseAccumX);
                LONG dy = static_cast<LONG>(mouseAccumY);
                if (dx != 0 || dy != 0) {
                    mouseAccumX -= static_cast<float>(dx);
                    mouseAccumY -= static_cast<float>(dy);
                    INPUT inp = {};
                    inp.type       = INPUT_MOUSE;
                    inp.mi.dwFlags = MOUSEEVENTF_MOVE;
                    inp.mi.dx      = dx;
                    inp.mi.dy      = dy;
                    SendInput(1, &inp, sizeof(INPUT));
                }
            }

            // --- Touchpad delta mouse ---
            // Edge cutoff (not the usual deadzone — real finger movement, not velocity, so no
            // center dead zone here): a touch resting past the calibrated xMax/yMax edge — an
            // accidental grip contact near the physical border is the usual cause — moves no
            // cursor at all this frame, checked against the RAW physical position (the literal
            // physical border, not wherever Analog/Zonas' calibrated remap happens to land).
            bool touchBeyondEdge = false;
            if (cfg->touchpad.surfaceMode == TouchpadSurfaceMode::Mouse) {
                const GamepadState& touchPhys = input->getPhysicalState();
                touchBeyondEdge = touchAxisBeyondMax(touchPhys.touch1X, cfg->touchpad.xMax) ||
                                  touchAxisBeyondMax(touchPhys.touch1Y, cfg->touchpad.yMax);
            }
            if (cfg->touchpad.surfaceMode == TouchpadSurfaceMode::Mouse && !touchBeyondEdge &&
                (state.touchDeltaX != 0.0f || state.touchDeltaY != 0.0f)) {
                constexpr float kTouchpadScale = 1.5f;
                mouseAccumX += state.touchDeltaX * kTouchpadScale;
                mouseAccumY += state.touchDeltaY * kTouchpadScale;
                LONG dx = static_cast<LONG>(mouseAccumX);
                LONG dy = static_cast<LONG>(mouseAccumY);
                if (dx != 0 || dy != 0) {
                    mouseAccumX -= static_cast<float>(dx);
                    mouseAccumY -= static_cast<float>(dy);
                    INPUT inp = {};
                    inp.type       = INPUT_MOUSE;
                    inp.mi.dwFlags = MOUSEEVENTF_MOVE;
                    inp.mi.dx      = dx;
                    inp.mi.dy      = dy;
                    SendInput(1, &inp, sizeof(INPUT));
                }
            }

            { std::lock_guard<std::mutex> lock(m_mutex); m_lastVirtualState = state; }
            spdlog::trace("[Virtual] L({:+.3f},{:+.3f}) R({:+.3f},{:+.3f}) LT:{:.3f} RT:{:.3f}",
                          state.leftX, state.leftY, state.rightX, state.rightY,
                          state.triggerL, state.triggerR);
            if (!editorOpen) output->update(state);
        }

        Sleep(8);
    }

        // ── End of run loop ───────────────────────────────────────────────────
        m_connected = false;
        m_deviceHub.close(selected.hidPath);  // done with this device — reconnect/switch opens fresh

        if (!m_running) break;  // normal stop — exit outer loop

        if (lostDevice) {
            // Device disconnected unexpectedly — rescan to find it again (path may have changed).
            lostDevice = false;
            lostPad    = selected;   // the scan takes this pad back, and no other in its place
            spdlog::info("[Reconnect] Scanning for device...");
            setStatus("Device disconnected — scanning...");
            // preSelected stays empty → outer loop rescans normally
        } else if (m_releasePending.exchange(false)) {
            // The user let go of this pad: show it to the rest of the system again and wait for a
            // pick. A switch requested in the same instant loses — the release was the last word.
            m_switchPending.store(false);
            m_hidHide.unhideDevice();
            releasedByUser = true;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_activeDevice = {};
                m_activeLayoutId.clear();
            }
            spdlog::info("[Release] Released: {} [VID={:04X} PID={:04X}]",
                selected.name, selected.vid, selected.pid);
            setStatus(std::string("Released: ") + selected.name);
            // preSelected stays empty → outer loop rescans, without auto-selecting
        } else {
            // Switch was requested: read the target and pre-select it for next iteration
            DeviceCandidate target;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                target = m_switchTarget;
            }
            m_switchPending.store(false);

            if (target.vid == 0) {
                spdlog::warn("[Switch] Target device no longer valid — rescanning.");
            } else {
                spdlog::info("[Switch] Switching to: {} [VID={:04X} PID={:04X}]",
                    target.name, target.vid, target.pid);
                preSelected = target;
            }
        }
        // Loop back to outer while — preSelected drives the next configure phase
    }
    // =========================================================================
    // End outer loop
    // =========================================================================

    m_hidHide.unhideDevice();
    m_connected = false;
    { std::lock_guard<std::mutex> lock(m_mutex); m_activeDevice = {}; }
    m_phase.store(EnginePhase::Stopped);
    setStatus("Stopped");
    spdlog::info("[PadEngine] thread stopped.");
}
