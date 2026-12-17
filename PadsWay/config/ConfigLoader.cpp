#include "ConfigLoader.h"
#include "ControllerModes.h"
#include "../nlohmann/json.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>

using json = nlohmann::json;

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

static ButtonAction parseButtonAction(const json& val) {
    ButtonAction action;

    if (val.is_string()) {
        // Formato corto: "b" → {physical:"b", virtual:"b"}
        action.type     = ButtonActionType::VirtualButton;
        action.name     = val.get<std::string>();
        action.physical = action.name;
        return action;
    }

    // Formato objeto — leer physical si está presente
    if (val.contains("physical"))
        action.physical = val["physical"].get<std::string>();

    // Determinar la acción
    if (val.contains("virtual")) {
        action.type = ButtonActionType::VirtualButton;
        action.name = val["virtual"].get<std::string>();
    } else if (val.contains("type")) {
        std::string type = val.at("type").get<std::string>();
        if (type == "bot") {
            action.type = ButtonActionType::Bot;
            action.name = val.at("name").get<std::string>();
        } else if (type == "macro") {
            action.type = ButtonActionType::Macro;
            action.name = val.at("name").get<std::string>();
            if (val.contains("execution"))
                action.execution = val["execution"].get<std::string>();
        } else if (type == "trigger") {
            action.type   = ButtonActionType::Trigger;
            action.target = val.at("target").get<std::string>();
            if (val.contains("axis")) action.axis = val["axis"].get<std::string>();
        } else if (type == "trigger_passthrough") {
            action.type   = ButtonActionType::TriggerPassthrough;
            action.target = val.at("target").get<std::string>();
        } else if (type == "keyboard") {
            action.type = ButtonActionType::Keyboard;
            if (val.contains("keys"))
                for (const auto& k : val["keys"])
                    action.keys.push_back(k.get<std::string>());
        } else if (type == "mouse_click") {
            action.type        = ButtonActionType::MouseClick;
            action.mouseButton = val.value("button", "left");
        }
    }
    // else: solo physical, sin acción (type queda VirtualButton con name vacío)

    return action;
}

// Parses an axis_actions JSON object into a map.
// Key format: "<virtual_axis>_pos" or "<virtual_axis>_neg" (e.g. "left_x_pos", "right_y_neg")
static std::unordered_map<std::string, HalfAxisAction> parseAxisActionsJson(const json& j) {
    std::unordered_map<std::string, HalfAxisAction> result;
    for (const auto& [key, val] : j.items()) {
        if (!key.empty() && key[0] == '_') continue;
        HalfAxisAction a;

        if (val.contains("ranges") && val["ranges"].is_array()) {
            a.type = HalfAxisActionType::Ranges;
            for (const auto& r : val["ranges"]) {
                TriggerRange tr;
                tr.from = r.value("from", 0.0f);
                tr.to   = r.value("to",   1.0f);
                if (r.contains("action")) {
                    tr.action    = parseButtonAction(r["action"]);
                    tr.hasAction = true;
                }
                a.ranges.push_back(tr);
            }
        } else if (val.contains("virtual")) {
            std::string v = val["virtual"].get<std::string>();
            if (v == "dpad_up" || v == "dpad_down" || v == "dpad_left" || v == "dpad_right") {
                a.type   = HalfAxisActionType::Dpad;
                a.target = v.substr(5); // strip "dpad_" → "up"|"down"|"left"|"right"
            } else if (isStickSlotDir(v)) {
                a.type   = HalfAxisActionType::StickSlot;
                a.target = v;
            } else if (v == "l2" || v == "r2" || v == "trigger_l" || v == "trigger_r") {
                a.type   = HalfAxisActionType::Trigger;
                a.target = v;
            } else {
                a.type   = HalfAxisActionType::VirtualButton;
                a.target = v;
            }
            a.threshold = val.value("threshold", kDigitalActivationThreshold);
        } else if (val.contains("target") && !val.contains("type")) {
            // Proportional mouse: { "target": "mouse_x|mouse_y", "speed": N } — N in px/s at full
            a.type   = HalfAxisActionType::MouseMove;
            a.target = val["target"].get<std::string>();
            a.speed  = val.value("speed", kDefaultMouseSpeed);
            a.invert = val.value("invert", false);
        } else if (val.contains("type")) {
            std::string type = val["type"].get<std::string>();
            if (type == "keyboard") {
                a.type = HalfAxisActionType::Keyboard;
                if (val.contains("keys"))
                    for (const auto& k : val["keys"])
                        a.keys.push_back(k.get<std::string>());
            } else if (type == "macro") {
                a.type      = HalfAxisActionType::Macro;
                a.target    = val.value("name", val.value("target", std::string{}));
                a.execution = val.value("execution", std::string{});
            } else if (type == "bot") {
                a.type   = HalfAxisActionType::Bot;
                a.target = val.value("name", val.value("target", std::string{}));
            } else if (type == "mouse_click") {
                a.type        = HalfAxisActionType::MouseClick;
                a.mouseButton = val.value("button", "left");
            } else if (type == "analog") {
                // Legacy: { "type": "analog", "target": "left_x", "out_dir": "pos", "scale": 1.0 }
                a.type   = HalfAxisActionType::Analog;
                a.target = val.value("target",  std::string{});
                a.outDir = val.value("out_dir", std::string{});
                a.scale  = val.value("scale",   1.0f);
            } else if (type == "button") {
                a.type   = HalfAxisActionType::VirtualButton;
                a.target = val.value("target", std::string{});
            } else if (type == "dpad") {
                a.type   = HalfAxisActionType::Dpad;
                a.target = val.value("target", std::string{});
            } else if (type == "mouse") {
                a.type        = HalfAxisActionType::MouseClick;
                a.mouseButton = val.value("button", "left");
            }
            a.threshold = val.value("threshold", kDigitalActivationThreshold);
        }

        result[key] = std::move(a);
    }
    return result;
}

// Parses a dpad_remap JSON object. String values that are stick slot dirs go
// to slots; other strings to remap; objects to actions.
static void parseDpadRemapJson(const json& j,
                               std::unordered_map<std::string, std::string>&  remap,
                               std::unordered_map<std::string, ButtonAction>& actions,
                               std::unordered_map<std::string, std::string>&  slots) {
    for (const auto& [dir, btn] : j.items()) {
        if (!dir.empty() && dir[0] == '_') continue;
        if (btn.is_string()) {
            const std::string val = btn.get<std::string>();
            if (isStickSlotDir(val))
                slots[dir] = val;
            else
                remap[dir] = val;
        } else if (btn.is_object())
            actions[dir] = parseButtonAction(btn);
    }
}

// Parses one trigger_actions side ("l2"/"r2" value): either a ranges object
// or a simple action.
static void parseTrigSideJson(const json& t,
                              ButtonAction& simpleAct, bool& hasSimple,
                              std::vector<TriggerRange>& ranges) {
    if (t.is_object() && t.contains("ranges") && t["ranges"].is_array()) {
        for (const auto& r : t["ranges"]) {
            TriggerRange tr;
            tr.from = r.value("from", 0.0f);
            tr.to   = r.value("to",   1.0f);
            if (r.contains("action")) {
                tr.action    = parseButtonAction(r["action"]);
                tr.hasAction = true;
            }
            ranges.push_back(tr);
        }
    } else {
        simpleAct = parseButtonAction(t);
        hasSimple = true;
    }
}

// Parses a buttons JSON object into a map.
// Keys starting with '_' are skipped (they are pseudo-comments).
static std::unordered_map<int, ButtonAction> parseButtonsJson(const json& buttonsJson) {
    std::unordered_map<int, ButtonAction> result;
    for (const auto& [key, val] : buttonsJson.items()) {
        if (!key.empty() && key[0] == '_') continue;
        result[std::stoi(key)] = parseButtonAction(val);
    }
    return result;
}

// Reads an entry's "mode": the pad's family ("d"/"x"/"s"), or "" when none was declared. "hid" (the old read-API value every entry used to carry) and a missing key both mean
// "not declared". Any other value throws, like a missing config_id: a typo must fail at load
// instead of silently reading as "no mode" (ARCHITECTURE.md "Tarea 6", mode).
static std::string parseControllerMode(const json& entry, const std::string& path,
                                       const std::string& configId) {
    const std::string mode = entry.value("mode", std::string{});
    if (mode.empty() || mode == "hid") return {};
    if (isKnownControllerMode(mode)) return mode;
    throw std::runtime_error("Unknown mode '" + mode + "' in " + path + ": " + configId);
}

// ---------------------------------------------------------------------------

std::vector<ControllerConfig> loadControllerConfigs(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open())
        return {};   // optional file: a missing controllers.json just means "no controllers yet"

    json root = json::parse(f);
    std::vector<ControllerConfig> result;

    for (const auto& c : root.at("controllers")) {
        ControllerConfig cfg;
        // Required, no fallback: a missing id must fail loudly here instead of every later
        // lookup silently missing the entry (no old-file conversion — see ARCHITECTURE.md
        // "Tarea 6").
        if (!c.contains("config_id") || c["config_id"].get<std::string>().empty())
            throw std::runtime_error("Controller entry without config_id in " + path + ": " +
                                     c.value("source_name", std::string("<no source_name>")));
        cfg.config_id    = c["config_id"].get<std::string>();
        if (findConfigById(result, cfg.config_id))
            throw std::runtime_error("Duplicate config_id in " + path + ": " + cfg.config_id);
        // Required too: an entry without ids can never be matched to a pad.
        if (!c.contains("ids") || !c["ids"].is_array() || c["ids"].empty())
            throw std::runtime_error("Controller entry without ids in " + path + ": " + cfg.config_id);
        for (const auto& idJson : c["ids"]) {
            ControllerHidId id;
            id.vid          = static_cast<uint16_t>(std::stoul(idJson.at("vid").get<std::string>(), nullptr, 16));
            id.pid          = static_cast<uint16_t>(std::stoul(idJson.at("pid").get<std::string>(), nullptr, 16));
            id.product_name = idJson.value("product_name", "");
            cfg.ids.push_back(std::move(id));
        }
        cfg.source_name  = c.at("source_name").get<std::string>();
        cfg.mode         = parseControllerMode(c, path, cfg.config_id);
        cfg.dpad         = c.value("dpad", "");
        cfg.layout_id    = c.value("layout_id", "");
        cfg.product_name  = c.value("product_name", "");
        cfg.protocol      = c.value("protocol",     "");
        if (c.contains("context_bots") && c["context_bots"].is_array())
            for (const auto& b : c["context_bots"])
                cfg.context_bots.push_back(b.get<std::string>());
        cfg.buttons     = parseButtonsJson(c.at("buttons"));
        // Derive stick slot assignments from button entries (virtual = slot direction).
        for (const auto& [bit, action] : cfg.buttons) {
            if (action.type == ButtonActionType::VirtualButton &&
                !action.physical.empty() && isStickSlotDir(action.name))
                cfg.stickSlots[action.name].push_back(action.physical);
        }

        for (const auto& [source, axisJson] : c.at("axes").items()) {
            AxisMapping m;
            m.target    = axisJson.at("target").get<std::string>();
            m.invert    = axisJson.value("invert",    false);
            m.stickId   = axisJson.value("stick_id",  std::string{});
            m.btnNeg    = axisJson.value("btn_neg",   std::string{});
            m.btnPos    = axisJson.value("btn_pos",   std::string{});
            m.threshold = axisJson.value("threshold", kDigitalActivationThreshold);
            // infer stickId from target for first-time load (no stick_id field yet)
            if (m.stickId.empty() &&
                (m.target == "left_x" || m.target == "left_y" ||
                 m.target == "right_x" || m.target == "right_y"))
                m.stickId = m.target;
            cfg.axes[source] = m;
        }

        if (c.contains("axis_actions"))
            cfg.axis_actions = parseAxisActionsJson(c.at("axis_actions"));

        if (c.contains("gyro_actions"))
            cfg.gyro_actions = parseAxisActionsJson(c.at("gyro_actions"));
        if (c.contains("accel_actions"))
            cfg.accel_actions = parseAxisActionsJson(c.at("accel_actions"));

        if (c.contains("touch_zone_actions") && c["touch_zone_actions"].is_object())
            for (const auto& [regionId, val] : c["touch_zone_actions"].items())
                cfg.touchZoneActions[regionId] = parseButtonAction(val);

        if (c.contains("touch_gesture_actions") && c["touch_gesture_actions"].is_object())
            for (const auto& [gestureId, val] : c["touch_gesture_actions"].items())
                cfg.touchGestureActions[gestureId] = parseButtonAction(val);

        if (c.contains("dpad_remap") && c["dpad_remap"].is_object()) {
            std::unordered_map<std::string, std::string> dpadSlots;
            parseDpadRemapJson(c["dpad_remap"], cfg.dpadRemap, cfg.dpadActions, dpadSlots);
            for (const auto& [dir, slot] : dpadSlots)
                cfg.stickSlots[slot].push_back("dpad_" + dir);
        }

        if (c.contains("trigger_actions") && c["trigger_actions"].is_object()) {
            const auto& ta = c["trigger_actions"];
            auto parseTrigSide = [&](const char* key,
                                     ButtonAction& simpleAct, bool& hasSimple,
                                     std::vector<TriggerRange>& ranges) {
                if (!ta.contains(key)) return;
                parseTrigSideJson(ta[key], simpleAct, hasSimple, ranges);
            };
            parseTrigSide("l2", cfg.triggerLAction, cfg.triggerLHasAction, cfg.triggerLRanges);
            parseTrigSide("r2", cfg.triggerRAction, cfg.triggerRHasAction, cfg.triggerRRanges);

            // Derive stickSlots from simple trigger actions targeting a slot direction.
            auto deriveTrigSlot = [&](ButtonAction& act, bool& hasAct, const char* src) {
                if (hasAct && act.type == ButtonActionType::VirtualButton &&
                    isStickSlotDir(act.name)) {
                    cfg.stickSlots[act.name].push_back(src);
                    hasAct = false;
                }
            };
            deriveTrigSlot(cfg.triggerLAction, cfg.triggerLHasAction, "l2");
            deriveTrigSlot(cfg.triggerRAction, cfg.triggerRHasAction, "r2");
        }

        if (c.contains("stick_slots") && c["stick_slots"].is_object()) {
            for (const auto& [slot, val] : c["stick_slots"].items()) {
                if (val.is_string())
                    cfg.stickSlots[slot].push_back(val.get<std::string>());
                else if (val.is_object() && val.contains("source"))
                    cfg.stickSlots[slot].push_back(val["source"].get<std::string>());
            }
        }

        if (c.contains("stick_calibration")) {
            const auto& sc = c["stick_calibration"];
            if (sc.contains("left")) {
                cfg.leftStickCalib.deadzone = sc["left"].value("deadzone", 0.0f);
                cfg.leftStickCalib.max      = sc["left"].value("max",      1.0f);
            }
            if (sc.contains("right")) {
                cfg.rightStickCalib.deadzone = sc["right"].value("deadzone", 0.0f);
                cfg.rightStickCalib.max      = sc["right"].value("max",      1.0f);
            }
        }

        if (c.contains("trigger_calibration")) {
            const auto& tc = c["trigger_calibration"];
            if (tc.contains("l2")) {
                cfg.triggerLCalib.deadzone = tc["l2"].value("deadzone", 0.0f);
                cfg.triggerLCalib.max      = tc["l2"].value("max",      1.0f);
            }
            if (tc.contains("r2")) {
                cfg.triggerRCalib.deadzone = tc["r2"].value("deadzone", 0.0f);
                cfg.triggerRCalib.max      = tc["r2"].value("max",      1.0f);
            }
        }

        if (c.contains("touchpad")) {
            const auto& tp        = c["touchpad"];
            cfg.touchpad.enabled     = tp.value("enabled",       false);
            cfg.touchpad.dataOffset  = tp.value("data_offset",   35);
            cfg.touchpad.maxX        = tp.value("max_x",         1919);
            cfg.touchpad.maxY        = tp.value("max_y",         942);
            cfg.touchpad.surfaceMode = touchpadSurfaceModeFromString(
                tp.value("surface_mode", std::string("unassigned")));
            cfg.touchpad.analogStickTarget = tp.value("analog_target", std::string{});
            cfg.touchpad.zoneTemplateId    = tp.value("zone_template_id", std::string{});
            cfg.touchpad.zones.clear();
            if (tp.contains("zones") && tp["zones"].is_array())
                for (const auto& zj : tp["zones"])
                    cfg.touchpad.zones.push_back(parseTouchZoneRegion(zj));
            cfg.touchpad.xMax = tp.value("x_max", 1.0f);
            cfg.touchpad.yMax = tp.value("y_max", 1.0f);
        }

        if (c.contains("imu")) {
            const auto& im  = c["imu"];
            cfg.imu.enabled = im.value("enabled", false);

            cfg.imu.gyroXOffset = im.value("gyro_x_offset", 13);
            cfg.imu.gyroYOffset = im.value("gyro_y_offset", 15);
            cfg.imu.gyroZOffset = im.value("gyro_z_offset", 17);
            cfg.imu.gyroScale   = im.value("gyro_scale", 1.0f / 32768.0f);
            cfg.imu.gyroXInvert = im.value("gyro_x_invert", false);
            cfg.imu.gyroYInvert = im.value("gyro_y_invert", false);
            cfg.imu.gyroZInvert = im.value("gyro_z_invert", false);

            cfg.imu.gyroXDeadzone = im.value("gyro_x_deadzone", 0.0f);
            cfg.imu.gyroYDeadzone = im.value("gyro_y_deadzone", 0.0f);
            cfg.imu.gyroZDeadzone = im.value("gyro_z_deadzone", 0.0f);
            cfg.imu.gyroXMax      = im.value("gyro_x_max", 1.0f);
            cfg.imu.gyroYMax      = im.value("gyro_y_max", 1.0f);
            cfg.imu.gyroZMax      = im.value("gyro_z_max", 1.0f);

            cfg.imu.accelXOffset = im.value("accel_x_offset", -1);
            cfg.imu.accelYOffset = im.value("accel_y_offset", -1);
            cfg.imu.accelZOffset = im.value("accel_z_offset", -1);
            cfg.imu.accelScale   = im.value("accel_scale", 1.0f / 32768.0f);
            cfg.imu.accelXInvert = im.value("accel_x_invert", false);
            cfg.imu.accelYInvert = im.value("accel_y_invert", false);
            cfg.imu.accelZInvert = im.value("accel_z_invert", false);

            cfg.imu.accelXDeadzone = im.value("accel_x_deadzone", 0.0f);
            cfg.imu.accelYDeadzone = im.value("accel_y_deadzone", 0.0f);
            cfg.imu.accelZDeadzone = im.value("accel_z_deadzone", 0.0f);
            cfg.imu.accelXMax      = im.value("accel_x_max", 1.0f);
            cfg.imu.accelYMax      = im.value("accel_y_max", 1.0f);
            cfg.imu.accelZMax      = im.value("accel_z_max", 1.0f);
            cfg.imu.gyroReplicaScale  = im.value("gyro_replica_scale", 1.0f);
            cfg.imu.accelReplicaScale = im.value("accel_replica_scale", 1.0f);
        }

        result.push_back(std::move(cfg));
    }

    return result;
}

const ControllerConfig* findConfig(const std::vector<ControllerConfig>& configs,
                                   uint16_t vid, uint16_t pid,
                                   const std::string& productName) {
    const ControllerConfig* best      = nullptr;
    int                     bestScore = -1;

    // Case-insensitive substring helper
    auto containsCI = [](const std::string& haystack, const std::string& needle) {
        if (needle.empty()) return true;
        auto it = std::search(haystack.begin(), haystack.end(),
                              needle.begin(),   needle.end(),
                              [](char a, char b){ return tolower((unsigned char)a)
                                                       == tolower((unsigned char)b); });
        return it != haystack.end();
    };

    for (const auto& c : configs) {
        // The entry scores as its best-matching id, -1 = none matches. product_name (the id's own,
        // else the entry's common one) is partial and case-insensitive against the device's HID
        // name; if declared and the device name doesn't contain it, that id doesn't match.
        int score = -1;
        for (const auto& id : c.ids) {
            if (id.vid != vid || id.pid != pid) continue;
            const std::string& name = id.product_name.empty() ? c.product_name : id.product_name;
            if (name.empty())                         score = (std::max)(score, 0);
            else if (containsCI(productName, name))   score = (std::max)(score, 2);
        }
        if (score < 0) continue;

        if (score > bestScore) {
            bestScore = score;
            best      = &c;
        }
    }
    return best;
}

const ControllerConfig* findConfigById(const std::vector<ControllerConfig>& configs,
                                       const std::string& configId) {
    if (configId.empty()) return nullptr;
    for (const auto& c : configs)
        if (c.config_id == configId) return &c;
    return nullptr;
}

std::string makeConfigId(const std::string& name, const std::vector<std::string>& existingIds) {
    // Byte-wise on purpose: any non-ASCII byte (UTF-8 accents, 'ñ'...) is "not a letter/digit"
    // and turns into the separator, so the id is always plain ASCII whatever the name.
    std::string base;
    for (unsigned char ch : name) {
        if (ch < 0x80 && std::isalnum(ch))
            base += static_cast<char>(std::tolower(ch));
        else if (!base.empty() && base.back() != '-')
            base += '-';
    }
    while (!base.empty() && base.back() == '-') base.pop_back();
    if (base.empty()) base = "controller";

    auto taken = [&](const std::string& id) {
        return std::find(existingIds.begin(), existingIds.end(), id) != existingIds.end();
    };
    std::string id = base;
    for (int suffix = 2; taken(id); ++suffix)
        id = base + "-" + std::to_string(suffix);
    return id;
}

void saveCalibration(const std::string& path, const std::string& configId,
                     const StickCalibration& leftStick, const StickCalibration& rightStick,
                     const TriggerCalibration& triggerL, const TriggerCalibration& triggerR,
                     const ImuConfig& imu, const TouchpadConfig& touchpad,
                     const std::vector<std::pair<std::string, bool>>& axisInverts) {
    nlohmann::ordered_json root;
    {
        std::ifstream in(path);
        if (in.is_open()) root = nlohmann::ordered_json::parse(in);
    }
    if (!root.contains("controllers") || !root["controllers"].is_array())
        throw std::runtime_error("No 'controllers' array in " + path);

    for (auto& ctrl : root["controllers"]) {
        if (ctrl.value("config_id", "") != configId) continue;

        auto& sc = ctrl["stick_calibration"];
        sc["left"]["deadzone"]  = leftStick.deadzone;
        sc["left"]["max"]       = leftStick.max;
        sc["right"]["deadzone"] = rightStick.deadzone;
        sc["right"]["max"]      = rightStick.max;

        auto& tc = ctrl["trigger_calibration"];
        tc["l2"]["deadzone"] = triggerL.deadzone;
        tc["l2"]["max"]      = triggerL.max;
        tc["r2"]["deadzone"] = triggerR.deadzone;
        tc["r2"]["max"]      = triggerR.max;

        // Merge into the existing "imu" object — offset/scale fields are the wizard's, left
        // untouched. Invert fields ARE written here now: CalibrationPanel lets the user flip a
        // wrongly-detected axis without re-running the wizard. Only into a device that already
        // has an "imu" section (the wizard creates it when it detects a gyro): operator[] would
        // otherwise create a stub block of defaults on every no-IMU controller saved here.
        if (ctrl.contains("imu")) {
            auto& im = ctrl["imu"];
            im["gyro_x_deadzone"]  = imu.gyroXDeadzone;
            im["gyro_y_deadzone"]  = imu.gyroYDeadzone;
            im["gyro_z_deadzone"]  = imu.gyroZDeadzone;
            im["gyro_x_max"]       = imu.gyroXMax;
            im["gyro_y_max"]       = imu.gyroYMax;
            im["gyro_z_max"]       = imu.gyroZMax;
            im["gyro_x_invert"]    = imu.gyroXInvert;
            im["gyro_y_invert"]    = imu.gyroYInvert;
            im["gyro_z_invert"]    = imu.gyroZInvert;
            im["accel_x_deadzone"] = imu.accelXDeadzone;
            im["accel_y_deadzone"] = imu.accelYDeadzone;
            im["accel_z_deadzone"] = imu.accelZDeadzone;
            im["accel_x_max"]      = imu.accelXMax;
            im["accel_y_max"]      = imu.accelYMax;
            im["accel_z_max"]      = imu.accelZMax;
            im["accel_x_invert"]   = imu.accelXInvert;
            im["accel_y_invert"]   = imu.accelYInvert;
            im["accel_z_invert"]   = imu.accelZInvert;
        }

        // Only into a device that already has a "touchpad" section — a no-touch controller
        // never gets one created just from opening Calibracion (mirrors the axes guard below).
        if (ctrl.contains("touchpad")) {
            auto& tpj = ctrl["touchpad"];
            tpj["x_max"] = touchpad.xMax;
            tpj["y_max"] = touchpad.yMax;
        }

        // Stick axis invert lives on the whole-axis `axes` map (keyed by HID source name), not
        // on StickCalibration — see this function's declaration comment. Skip any HID key this
        // file doesn't have (shouldn't happen: CalibrationPanel only builds this list from keys
        // it already found in the loaded config, but a stale/hand-edited file is possible).
        if (ctrl.contains("axes") && ctrl["axes"].is_object()) {
            for (const auto& [hidKey, invert] : axisInverts) {
                if (ctrl["axes"].contains(hidKey))
                    ctrl["axes"][hidKey]["invert"] = invert;
            }
        }

        std::ofstream f(path);
        if (!f.is_open())
            throw std::runtime_error("Cannot write " + path);
        f << root.dump(2);  // same indent as MappingModel/BindingWizard, the other writers of this file
        return;
    }
    throw std::runtime_error("config_id not found in " + path + ": " + configId);
}

std::unordered_map<std::string, std::string> loadMacroLibrary(const std::string& path) {
    std::unordered_map<std::string, std::string> result;
    std::ifstream f(path);
    if (!f.is_open()) return result;  // optional file — no error if missing
    json root = json::parse(f);
    for (const auto& [name, val] : root.items())
        result[name] = val.get<std::string>();
    return result;
}

void saveMacroLibrary(const std::string& path,
                      const std::vector<std::pair<std::string, std::string>>& macros) {
    json root;
    for (const auto& [name, dsl] : macros)
        root[name] = dsl;
    std::ofstream f(path);
    if (!f.is_open())
        throw std::runtime_error("Cannot write " + path);
    f << root.dump(4);
}

void saveVirtualPadOutputType(const std::string& path, VirtualOutputType outputType) {
    // Parse the existing file as an ORDERED object so we don't reshuffle the user's
    // hand-edited keys; if it's missing or corrupt, fall back to an empty object.
    nlohmann::ordered_json root;
    {
        std::ifstream in(path);
        if (in.is_open()) {
            try { root = nlohmann::ordered_json::parse(in); }
            catch (...) { root = nlohmann::ordered_json::object(); }
        }
    }
    root["output_type"] = (outputType == VirtualOutputType::DualShock) ? "dualshock" : "xbox";
    std::ofstream f(path);
    if (!f.is_open())
        throw std::runtime_error("Cannot write " + path);
    f << root.dump(4);
}

VirtualPadConfig loadVirtualPadConfig(const std::string& path) {
    VirtualPadConfig cfg;
    std::ifstream f(path);
    if (!f.is_open()) return cfg;  // optional file — return defaults
    json root = json::parse(f);
    auto parseHex16 = [](const json& j, const char* key, uint16_t& out) {
        if (j.contains(key) && j[key].is_string())
            out = static_cast<uint16_t>(std::stoul(j[key].get<std::string>(), nullptr, 16));
    };
    // Back-compat: a legacy single virtual_vid/virtual_pid maps to the Xbox identity.
    parseHex16(root, "virtual_vid", cfg.xboxVid);
    parseHex16(root, "virtual_pid", cfg.xboxPid);
    // Per-type identities (current schema).
    parseHex16(root, "virtual_x_vid",      cfg.xboxVid);
    parseHex16(root, "virtual_x_pid",      cfg.xboxPid);
    parseHex16(root, "virtual_direct_vid", cfg.directVid);
    parseHex16(root, "virtual_direct_pid", cfg.directPid);
    if (root.contains("log_level"))
        cfg.logLevel = root["log_level"].get<std::string>();
    if (root.contains("locale"))
        cfg.locale = root["locale"].get<std::string>();
    if (root.contains("font_size") && root["font_size"].is_number())
        cfg.fontSize = root["font_size"].get<float>();
    if (root.contains("console") && root["console"].is_boolean())
        cfg.console = root["console"].get<bool>();
    if (root.contains("output_type") && root["output_type"].is_string()) {
        std::string t = root["output_type"].get<std::string>();
        std::transform(t.begin(), t.end(), t.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        // DualShock for the DS4/DirectInput aliases; anything else (incl. "xbox",
        // "xinput", a typo, or a missing key) keeps the safe Xbox default.
        if (t == "ds4" || t == "dualshock" || t == "dinput" || t == "directinput")
            cfg.outputType = VirtualOutputType::DualShock;
        else
            cfg.outputType = VirtualOutputType::Xbox;
    }
    if (root.contains("pad_configurations") && root["pad_configurations"].is_object()) {
        const auto& pc = root["pad_configurations"];
        if (pc.contains("accepted_xbox_buttons") && pc["accepted_xbox_buttons"].is_array()) {
            cfg.acceptedXboxButtons.clear();
            for (const auto& b : pc["accepted_xbox_buttons"])
                cfg.acceptedXboxButtons.push_back(b.get<std::string>());
        }
        if (pc.contains("stick_select_threshold") && pc["stick_select_threshold"].is_number())
            cfg.stickSelectThreshold = pc["stick_select_threshold"].get<float>();
        if (pc.contains("stick_hold_ms") && pc["stick_hold_ms"].is_number_integer())
            cfg.stickHoldMs = pc["stick_hold_ms"].get<int>();
        if (pc.contains("gyro_select_threshold") && pc["gyro_select_threshold"].is_number())
            cfg.gyroSelectThreshold = pc["gyro_select_threshold"].get<float>();
        if (pc.contains("accel_select_threshold") && pc["accel_select_threshold"].is_number())
            cfg.accelSelectThreshold = pc["accel_select_threshold"].get<float>();
        // Slider range for MouseMove speed. Applied only as a valid pair (0 < min < max), so a
        // typo can't leave the slider unusable; otherwise the defaults stay.
        float speedMin = cfg.mouseSpeedMin;
        float speedMax = cfg.mouseSpeedMax;
        if (pc.contains("mouse_speed_min") && pc["mouse_speed_min"].is_number())
            speedMin = pc["mouse_speed_min"].get<float>();
        if (pc.contains("mouse_speed_max") && pc["mouse_speed_max"].is_number())
            speedMax = pc["mouse_speed_max"].get<float>();
        if (speedMin > 0.0f && speedMin < speedMax) {
            cfg.mouseSpeedMin = speedMin;
            cfg.mouseSpeedMax = speedMax;
        }
    }
    return cfg;
}

GameProfile loadGameProfile(const std::string& path) {
    GameProfile profile;
    std::ifstream f(path);
    if (!f.is_open()) return profile;

    json root = json::parse(f);
    profile.profile_name = root.value("profile_name", "");

    if (root.contains("buttons") && root["buttons"].is_object()) {
        for (const auto& [key, val] : root["buttons"].items()) {
            if (!key.empty() && key[0] == '_') continue;
            profile.buttons[key] = parseButtonAction(val);
        }
    }
    if (root.contains("axes") && root["axes"].is_object()) {
        for (const auto& [key, val] : root["axes"].items()) {
            if (!key.empty() && key[0] == '_') continue;
            AxisMapping m;
            m.target    = val.value("target",   std::string{});
            m.invert    = val.value("invert",    false);
            m.stickId   = val.value("stick_id",  std::string{});
            m.btnNeg    = val.value("btn_neg",   std::string{});
            m.btnPos    = val.value("btn_pos",   std::string{});
            m.threshold = val.value("threshold", kDigitalActivationThreshold);
            profile.axes[key] = m;
        }
    }
    if (root.contains("axis_actions") && root["axis_actions"].is_object()) {
        profile.hasAxisActions = true;
        profile.axis_actions   = parseAxisActionsJson(root["axis_actions"]);
    }
    if (root.contains("gyro_actions") && root["gyro_actions"].is_object()) {
        profile.hasGyroActions = true;
        profile.gyro_actions   = parseAxisActionsJson(root["gyro_actions"]);
    }
    if (root.contains("accel_actions") && root["accel_actions"].is_object()) {
        profile.hasAccelActions = true;
        profile.accel_actions   = parseAxisActionsJson(root["accel_actions"]);
    }
    if (root.contains("touch_zone_actions") && root["touch_zone_actions"].is_object()) {
        profile.hasTouchZoneActions = true;
        for (const auto& [regionId, val] : root["touch_zone_actions"].items())
            profile.touch_zone_actions[regionId] = parseButtonAction(val);
    }
    if (root.contains("touch_gesture_actions") && root["touch_gesture_actions"].is_object()) {
        profile.hasTouchGestureActions = true;
        for (const auto& [gestureId, val] : root["touch_gesture_actions"].items())
            profile.touch_gesture_actions[gestureId] = parseButtonAction(val);
    }
    if (root.contains("touchpad") && root["touchpad"].is_object()) {
        const auto& tp = root["touchpad"];
        // Only set the has* flag when the specific sub-key is present — a profile's "touchpad"
        // object must never imply calibration (dataOffset/maxX/maxY/enabled stay Normal-mode-only,
        // unlike controllers.json's).
        if (tp.contains("surface_mode")) {
            profile.hasTouchSurfaceMode = true;
            profile.touchSurfaceMode = touchpadSurfaceModeFromString(
                tp.value("surface_mode", std::string("unassigned")));
        }
        if (tp.contains("analog_target")) {
            profile.hasTouchAnalogTarget = true;
            profile.touchAnalogStickTarget = tp.value("analog_target", std::string{});
        }
        if (tp.contains("zone_template_id")) {
            profile.hasTouchZoneTemplate = true;
            profile.touchZoneTemplateId = tp.value("zone_template_id", std::string{});
        }
        if (tp.contains("zones") && tp["zones"].is_array()) {
            profile.hasTouchZones = true;
            for (const auto& zj : tp["zones"])
                profile.touchZones.push_back(parseTouchZoneRegion(zj));
        }
    }
    if (root.contains("dpad_remap") && root["dpad_remap"].is_object()) {
        profile.hasDpadRemap = true;
        parseDpadRemapJson(root["dpad_remap"],
                           profile.dpadRemap, profile.dpadActions, profile.dpadSlots);
    }
    if (root.contains("trigger_actions") && root["trigger_actions"].is_object()) {
        const auto& ta = root["trigger_actions"];
        // A null side is a tombstone: reset that trigger to default behaviour.
        if (ta.contains("l2")) {
            profile.hasTriggerL = true;
            if (!ta["l2"].is_null())
                parseTrigSideJson(ta["l2"], profile.triggerLAction,
                                  profile.triggerLHasAction, profile.triggerLRanges);
        }
        if (ta.contains("r2")) {
            profile.hasTriggerR = true;
            if (!ta["r2"].is_null())
                parseTrigSideJson(ta["r2"], profile.triggerRAction,
                                  profile.triggerRHasAction, profile.triggerRRanges);
        }
    }
    if (root.contains("context_bots") && root["context_bots"].is_array())
        for (const auto& b : root["context_bots"])
            profile.context_bots.push_back(b.get<std::string>());
    return profile;
}

// Removes a source ("a", "dpad_up", "l2"…) from every stick slot entry.
static void removeSlotSource(
        std::unordered_map<std::string, std::vector<std::string>>& slots,
        const std::string& source) {
    for (auto it = slots.begin(); it != slots.end(); ) {
        auto& v = it->second;
        v.erase(std::remove(v.begin(), v.end(), source), v.end());
        if (v.empty()) it = slots.erase(it);
        else           ++it;
    }
}

int findProfileButtonBit(const ControllerConfig& base, const std::string& key) {
    auto bitOfPhysical = [&base](const std::string& physical) {
        for (const auto& [bit, action] : base.buttons)
            if (!action.physical.empty() && action.physical == physical) return bit;
        return -1;
    };
    const std::string prefix = kProfilePhysicalKeyPrefix;
    if (key.rfind(prefix, 0) == 0) return bitOfPhysical(key.substr(prefix.size()));
    // "touch_btn" names the touchpad click itself, never a button the base config sends there.
    if (key == "touch_btn") return bitOfPhysical(key);

    int virtualBit = -1;
    for (const auto& [bit, action] : base.buttons) {
        if (action.type != ButtonActionType::VirtualButton || action.name != key) continue;
        if (action.physical == key) return bit;
        if (virtualBit == -1 || bit < virtualBit) virtualBit = bit;   // map order is not stable
    }
    // Fallback for buttons without a virtual Xbox equivalent (lp, rp, l4, r4…)
    return virtualBit != -1 ? virtualBit : bitOfPhysical(key);
}

ControllerConfig applyProfile(const ControllerConfig& base, const GameProfile& profile) {
    ControllerConfig result = base;

    // ── Buttons ──────────────────────────────────────────────────────────────
    for (const auto& [key, override_action] : profile.buttons) {
        const int targetBit = findProfileButtonBit(base, key);
        if (targetBit == -1) continue;
        const ButtonAction& baseAct = base.buttons.at(targetBit);
        // Keep stick slot sources in sync with the overridden assignment.
        if (baseAct.type == ButtonActionType::VirtualButton &&
            isStickSlotDir(baseAct.name) && !baseAct.physical.empty())
            removeSlotSource(result.stickSlots, baseAct.physical);
        result.buttons[targetBit] = override_action;
        ButtonAction& newAct = result.buttons[targetBit];
        if (newAct.physical.empty())
            newAct.physical = baseAct.physical;
        if (newAct.type == ButtonActionType::VirtualButton &&
            isStickSlotDir(newAct.name) && !newAct.physical.empty())
            result.stickSlots[newAct.name].push_back(newAct.physical);
    }

    // ── Axes ─────────────────────────────────────────────────────────────────
    // Build virtual axis name -> HID source map from the base config.
    // stick_id (the physical stick identity, which the editor uses as key) wins
    // over target so profiles keep addressing the same physical axis even when
    // the base config already remaps it.
    std::unordered_map<std::string, std::string> virtualToSource;
    for (const auto& [source, mapping] : base.axes)
        if (!mapping.target.empty() && !virtualToSource.count(mapping.target))
            virtualToSource[mapping.target] = source;
    for (const auto& [source, mapping] : base.axes)
        if (!mapping.stickId.empty())
            virtualToSource[mapping.stickId] = source;

    for (const auto& [virtualAxis, newMapping] : profile.axes) {
        auto it = virtualToSource.find(virtualAxis);
        if (it == virtualToSource.end()) continue;  // controller doesn't have this axis
        result.axes[it->second] = newMapping;
    }

    // ── Axis actions (whole-section replace) ─────────────────────────────────
    if (profile.hasAxisActions)
        result.axis_actions = profile.axis_actions;

    // ── Gyro / accel actions (whole-section replace) ─────────────────────────
    if (profile.hasGyroActions)
        result.gyro_actions = profile.gyro_actions;
    if (profile.hasAccelActions)
        result.accel_actions = profile.accel_actions;

    // ── Touch zone / gesture actions (whole-section replace) ─────────────────
    if (profile.hasTouchZoneActions)
        result.touchZoneActions = profile.touch_zone_actions;
    if (profile.hasTouchGestureActions)
        result.touchGestureActions = profile.touch_gesture_actions;

    // ── Touchpad surface mode / analog target / zone template+geometry (independent per-field) ─
    if (profile.hasTouchSurfaceMode)
        result.touchpad.surfaceMode = profile.touchSurfaceMode;
    if (profile.hasTouchAnalogTarget)
        result.touchpad.analogStickTarget = profile.touchAnalogStickTarget;
    if (profile.hasTouchZoneTemplate)
        result.touchpad.zoneTemplateId = profile.touchZoneTemplateId;
    if (profile.hasTouchZones)
        result.touchpad.zones = profile.touchZones;

    // ── Dpad (whole-section replace) ─────────────────────────────────────────
    if (profile.hasDpadRemap) {
        result.dpadRemap.clear();
        result.dpadActions.clear();
        for (const char* d : { "up", "down", "left", "right" })
            removeSlotSource(result.stickSlots, std::string("dpad_") + d);
        result.dpadRemap   = profile.dpadRemap;
        result.dpadActions = profile.dpadActions;
        for (const auto& [dir, slot] : profile.dpadSlots)
            result.stickSlots[slot].push_back("dpad_" + dir);
    }

    // ── Triggers (per-side replace) ──────────────────────────────────────────
    auto applyTrigSide = [&result](bool hasSide, const ButtonAction& act, bool hasAct,
                                   const std::vector<TriggerRange>& ranges, const char* src,
                                   ButtonAction& outAct, bool& outHas,
                                   std::vector<TriggerRange>& outRanges) {
        if (!hasSide) return;
        removeSlotSource(result.stickSlots, src);
        outAct    = act;
        outHas    = hasAct;
        outRanges = ranges;
        // Same derivation as the controller loader: a simple action targeting a
        // stick slot dir becomes a slot source instead of a trigger action.
        if (outHas && outAct.type == ButtonActionType::VirtualButton &&
            isStickSlotDir(outAct.name)) {
            result.stickSlots[outAct.name].push_back(src);
            outHas = false;
        }
    };
    applyTrigSide(profile.hasTriggerL, profile.triggerLAction, profile.triggerLHasAction,
                  profile.triggerLRanges, "l2",
                  result.triggerLAction, result.triggerLHasAction, result.triggerLRanges);
    applyTrigSide(profile.hasTriggerR, profile.triggerRAction, profile.triggerRHasAction,
                  profile.triggerRRanges, "r2",
                  result.triggerRAction, result.triggerRHasAction, result.triggerRRanges);

    return result;
}

// ---------------------------------------------------------------------------
// Component System — PhysicalController
// ---------------------------------------------------------------------------

static std::optional<ComponentId> physicalNameToComponentId(const std::string& phys) {
    if (phys == "a")                     return ComponentId::BtnA;
    if (phys == "b")                     return ComponentId::BtnB;
    if (phys == "x")                     return ComponentId::BtnX;
    if (phys == "y")                     return ComponentId::BtnY;
    if (phys == "l1")                    return ComponentId::BtnLB;
    if (phys == "r1")                    return ComponentId::BtnRB;
    if (phys == "l3")                    return ComponentId::BtnL3;
    if (phys == "r3")                    return ComponentId::BtnR3;
    if (phys == "select" || phys == "back") return ComponentId::BtnBack;
    if (phys == "start")                 return ComponentId::BtnStart;
    if (phys == "home")                  return ComponentId::BtnHome;
    if (phys == "l4")                    return ComponentId::BtnL4;
    if (phys == "r4")                    return ComponentId::BtnR4;
    if (phys == "lp" || phys == "l5")   return ComponentId::BtnLP;
    if (phys == "rp" || phys == "r5")   return ComponentId::BtnRP;
    if (phys == "mute")                  return ComponentId::BtnMute;
    return std::nullopt;
}

static std::optional<ButtonId> virtualNameToButtonId(const std::string& name) {
    if (name == "a")                        return ButtonId::A;
    if (name == "b")                        return ButtonId::B;
    if (name == "x")                        return ButtonId::X;
    if (name == "y")                        return ButtonId::Y;
    if (name == "l1" || name == "lb")       return ButtonId::LB;
    if (name == "r1" || name == "rb")       return ButtonId::RB;
    if (name == "l3")                       return ButtonId::L3;
    if (name == "r3")                       return ButtonId::R3;
    if (name == "select" || name == "back") return ButtonId::Back;
    if (name == "start")                    return ButtonId::Start;
    if (name == "home")                     return ButtonId::Home;
    if (name == "touch_btn")                return ButtonId::Touch;
    return std::nullopt;
}

// dpad_remap stores a dpad-to-dpad reassignment as "dpad_up"/"dpad_down"/"dpad_left"/"dpad_right"
// (see MappingEditor::onVirtHit's vShort). Resolves that string to the target DpadDir.
static std::optional<DpadDir> dpadRemapNameToDpadDir(const std::string& name) {
    if (name == "dpad_up")    return DpadDir::Up;
    if (name == "dpad_down")  return DpadDir::Down;
    if (name == "dpad_left")  return DpadDir::Left;
    if (name == "dpad_right") return DpadDir::Right;
    return std::nullopt;
}

static std::optional<StickSlotId> slotStringToStickSlotId(const std::string& s) {
    if (s == "left_x_pos")  return StickSlotId::LeftXPos;
    if (s == "left_x_neg")  return StickSlotId::LeftXNeg;
    if (s == "left_y_pos")  return StickSlotId::LeftYPos;
    if (s == "left_y_neg")  return StickSlotId::LeftYNeg;
    if (s == "right_x_pos") return StickSlotId::RightXPos;
    if (s == "right_x_neg") return StickSlotId::RightXNeg;
    if (s == "right_y_pos") return StickSlotId::RightYPos;
    if (s == "right_y_neg") return StickSlotId::RightYNeg;
    return std::nullopt;
}

static std::optional<ComponentId> slotStringToComponentId(const std::string& s) {
    if (s == "left_x_pos")  return ComponentId::LeftXPos;
    if (s == "left_x_neg")  return ComponentId::LeftXNeg;
    if (s == "left_y_pos")  return ComponentId::LeftYPos;
    if (s == "left_y_neg")  return ComponentId::LeftYNeg;
    if (s == "right_x_pos") return ComponentId::RightXPos;
    if (s == "right_x_neg") return ComponentId::RightXNeg;
    if (s == "right_y_pos") return ComponentId::RightYPos;
    if (s == "right_y_neg") return ComponentId::RightYNeg;
    return std::nullopt;
}

static MouseButton stringToMouseButton2(const std::string& s) {
    if (s == "right")   return MouseButton::Right;
    if (s == "middle")  return MouseButton::Middle;
    if (s == "forward") return MouseButton::Forward;
    if (s == "back")    return MouseButton::Back;
    return MouseButton::Left;
}

static MouseAxis stringToMouseAxis(const std::string& s) {
    return (s == "mouse_y") ? MouseAxis::Y : MouseAxis::X;
}

// Translates a ButtonAction (existing system) to a VirtualTarget.
// Returns nullopt when the action has no meaningful virtual output.
static std::optional<VirtualTarget> buttonActionToVT(const ButtonAction& action) {
    switch (action.type) {
        case ButtonActionType::VirtualButton: {
            if (action.name.empty()) return std::nullopt;
            if (action.name == "dpad_up")    return VirtualDpadDir{DpadDir::Up};
            if (action.name == "dpad_down")  return VirtualDpadDir{DpadDir::Down};
            if (action.name == "dpad_left")  return VirtualDpadDir{DpadDir::Left};
            if (action.name == "dpad_right") return VirtualDpadDir{DpadDir::Right};
            if (isStickSlotDir(action.name)) {
                auto slot = slotStringToStickSlotId(action.name);
                if (slot) return VirtualStickSlot{*slot};
            }
            if (action.name == "l2" || action.name == "trigger_l") return VirtualTrigger{TriggerSide::L};
            if (action.name == "r2" || action.name == "trigger_r") return VirtualTrigger{TriggerSide::R};
            auto bid = virtualNameToButtonId(action.name);
            if (bid) return VirtualButton{*bid};
            return std::nullopt;
        }
        case ButtonActionType::Trigger:
            if (action.target == "l2") return VirtualTrigger{TriggerSide::L};
            if (action.target == "r2") return VirtualTrigger{TriggerSide::R};
            return VirtualPassthrough{};
        case ButtonActionType::TriggerPassthrough:
            return VirtualPassthrough{};
        case ButtonActionType::Bot:
            return VirtualBot{action.name};
        case ButtonActionType::Macro:
            return VirtualMacro{action.name};
        case ButtonActionType::Keyboard:
            return VirtualKeyboard{};   // key codes are strings in existing system; left empty, resolved in P3
        case ButtonActionType::MouseClick:
            return VirtualMouseClick{stringToMouseButton2(action.mouseButton)};
    }
    return std::nullopt;
}

// Translates a HalfAxisAction (existing system) to a VirtualTarget.
static std::optional<VirtualTarget> halfAxisActionToVT(const HalfAxisAction& action) {
    switch (action.type) {
        case HalfAxisActionType::VirtualButton: {
            auto bid = virtualNameToButtonId(action.target);
            if (bid) return VirtualButton{*bid};
            return std::nullopt;
        }
        case HalfAxisActionType::Dpad:
            if (action.target == "up")    return VirtualDpadDir{DpadDir::Up};
            if (action.target == "down")  return VirtualDpadDir{DpadDir::Down};
            if (action.target == "left")  return VirtualDpadDir{DpadDir::Left};
            if (action.target == "right") return VirtualDpadDir{DpadDir::Right};
            return std::nullopt;
        case HalfAxisActionType::Trigger:
            if (action.target == "l2" || action.target == "trigger_l") return VirtualTrigger{TriggerSide::L};
            if (action.target == "r2" || action.target == "trigger_r") return VirtualTrigger{TriggerSide::R};
            return std::nullopt;
        case HalfAxisActionType::StickSlot: {
            auto slot = slotStringToStickSlotId(action.target);
            if (slot) return VirtualStickSlot{*slot};
            return std::nullopt;
        }
        case HalfAxisActionType::Keyboard:
            return VirtualKeyboard{};
        case HalfAxisActionType::Macro:
            return VirtualMacro{action.target};
        case HalfAxisActionType::Bot:
            return VirtualBot{action.target};
        case HalfAxisActionType::MouseClick:
            return VirtualMouseClick{stringToMouseButton2(action.mouseButton)};
        case HalfAxisActionType::MouseMove:
            return VirtualMouseMove{stringToMouseAxis(action.target), action.speed, action.invert};
        case HalfAxisActionType::Analog:
        case HalfAxisActionType::Ranges:
            return std::nullopt;  // handled by caller
    }
    return std::nullopt;
}

// Builds a RangedHalfAxis from a simple trigger action + optional ranges.
static RangedHalfAxis buildRangedHalfAxisFromTrigger(const ButtonAction& simple, bool hasAction,
                                                      const std::vector<TriggerRange>& ranges) {
    RangedHalfAxis rha;
    if (!ranges.empty()) {
        for (const auto& tr : ranges) {
            if (!tr.hasAction) continue;
            auto vt = buttonActionToVT(tr.action);
            if (vt) rha.ranges.push_back({tr.from, tr.to, *vt});
        }
    } else if (hasAction) {
        auto vt = buttonActionToVT(simple);
        if (vt) {
            bool digital = std::holds_alternative<VirtualButton>(*vt)     ||
                           std::holds_alternative<VirtualDpadDir>(*vt)    ||
                           std::holds_alternative<VirtualMacro>(*vt)      ||
                           std::holds_alternative<VirtualKeyboard>(*vt)   ||
                           std::holds_alternative<VirtualMouseClick>(*vt);
            rha.ranges.push_back({digital ? kDigitalActivationThreshold : 0.0f, 1.0f, *vt, digital});
        }
        // empty ranges = implicit VirtualPassthrough
    }
    return rha;
}

// Builds a RangedHalfAxis from a HalfAxisAction (axis_actions).
static RangedHalfAxis buildRangedHalfAxisFromHalf(const HalfAxisAction& action) {
    RangedHalfAxis rha;
    if (action.type == HalfAxisActionType::Ranges) {
        for (const auto& tr : action.ranges) {
            if (!tr.hasAction) continue;
            auto vt = buttonActionToVT(tr.action);
            if (vt) rha.ranges.push_back({tr.from, tr.to, *vt});
        }
    } else {
        auto vt = halfAxisActionToVT(action);
        if (vt) {
            // Digital targets (VirtualButton, Dpad) fire at value=1.0 regardless of magnitude.
            // Using threshold as the lower bound prevents them from activating at stick rest (value=0).
            // Proportional targets (StickSlot, Trigger, MouseMove, Analog) start from 0.
            bool digital = (action.type == HalfAxisActionType::VirtualButton ||
                            action.type == HalfAxisActionType::Dpad);
            rha.ranges.push_back({digital ? action.threshold : 0.0f, 1.0f, *vt, digital});
        }
    }
    return rha;
}

// Builds a PhysicalGyro/PhysicalAccel (same 6-field shape) from a HalfAxisAction map keyed by
// "x_pos"/"x_neg"/"y_pos"/"y_neg"/"z_pos"/"z_neg". Missing keys stay as an empty RangedHalfAxis
// (implicit passthrough), same convention as every other half-axis in this file.
template <typename ImuComponent>
static ImuComponent buildImuComponent(const std::unordered_map<std::string, HalfAxisAction>& actions) {
    ImuComponent comp;
    auto get = [&](const char* key) -> RangedHalfAxis {
        auto it = actions.find(key);
        return it != actions.end() ? buildRangedHalfAxisFromHalf(it->second) : RangedHalfAxis{};
    };
    comp.xPos = get("x_pos"); comp.xNeg = get("x_neg");
    comp.yPos = get("y_pos"); comp.yNeg = get("y_neg");
    comp.zPos = get("z_pos"); comp.zNeg = get("z_neg");
    return comp;
}

// Applies one button's action to the PhysicalController's base layer — shared by
// parsePhysicalController() (raw JSON, first load) and rebuildPhysicalControllerFromConfig()
// (already-parsed ControllerConfig, hot-reload after a Mapeador edit). Returns true if this
// entry was the touch_btn one, regardless of whether it resolved to a valid VirtualTarget —
// rebuild needs that to know whether to touch the Touchpad's clickTarget at all; parsing from
// raw JSON only cares whether touchClickTarget ended up with a value.
//
// explicitClear: parsing starts from an empty baseLayer, so an unbound action just leaves the
// slot untouched; hot-reload must unbind a slot whose action a profile or edit just removed, so
// it clears the slot to std::nullopt instead of leaving the previous PhysicalButton in place.
static bool applyButtonComponent(PhysicalController& ctrl, uint8_t bit, const ButtonAction& action,
                                  std::optional<VirtualTarget>& touchClickTarget, bool explicitClear) {
    if (action.physical.empty()) return false;
    if (action.physical == "touch_btn") {
        if (explicitClear) touchClickTarget = buttonActionToVT(action);
        else if (auto vt = buttonActionToVT(action)) touchClickTarget = *vt;
        return true;
    }
    auto cid = physicalNameToComponentId(action.physical);
    if (!cid) return false;
    auto vt = buttonActionToVT(action);
    if (vt)               ctrl.baseLayer[static_cast<size_t>(*cid)] = PhysicalButton{bit, *vt};
    else if (explicitClear) ctrl.baseLayer[static_cast<size_t>(*cid)] = std::nullopt;
    return false;
}

// Resolves one dpad direction into a PhysicalDpadDir, layering overrides over the default
// VirtualPassthrough in priority order (later non-empty layers win) — shared by
// parsePhysicalController() and rebuildPhysicalControllerFromConfig(). Both persistence formats
// use the same layering (whole-axis stick-slot remap, then a bare button remap, then an explicit
// dpad action wins last); they just feed it from differently-shaped sources (raw JSON vs
// already-parsed ControllerConfig), so each caller computes its own layers and hands them here.
static PhysicalDpadDir resolveDpadDir(DpadDir dir,
                                       std::initializer_list<std::optional<VirtualTarget>> layers) {
    PhysicalDpadDir comp{dir, VirtualPassthrough{}};
    for (const auto& layer : layers)
        if (layer) comp.target = *layer;
    return comp;
}

static PhysicalController parsePhysicalController(const json& c) {
    PhysicalController ctrl;
    ctrl.configId = c.value("config_id", "");
    ctrl.name = c.value("source_name", "");

    auto setBase = [&](ComponentId id, PhysicalComponent comp) {
        ctrl.baseLayer[static_cast<size_t>(id)] = std::move(comp);
    };

    // Boton channel (btnTouch) target, stashed here and merged into the touchpad section below —
    // "touch_btn" isn't a physicalNameToComponentId() case since it doesn't drive a PhysicalButton
    // (no HID bit array to test; "pressed" is physical.btnTouch, read directly by
    // PhysicalTouchpad::process()), it merges into PhysicalTouchpad::clickTarget instead.
    std::optional<VirtualTarget> touchClickTarget;

    // ── Buttons ──────────────────────────────────────────────────────────────
    if (c.contains("buttons")) {
        for (const auto& [key, val] : c["buttons"].items()) {
            if (!key.empty() && key[0] == '_') continue;
            ButtonAction action = parseButtonAction(val);
            uint8_t bit = static_cast<uint8_t>(std::stoi(key));
            applyButtonComponent(ctrl, bit, action, touchClickTarget, /*explicitClear=*/false);
        }
    }

    // ── Dpad ─────────────────────────────────────────────────────────────────
    // Default: each direction passes through to its natural DpadDir.
    // Overridden by dpad_remap (string: stick-slot or button name; object: full ButtonAction)
    // then dpad_actions (object: full ButtonAction, wins last).
    if (!c.value("dpad", "").empty()) {
        static const std::pair<const char*, std::pair<DpadDir, ComponentId>> kDpadDefaults[] = {
            {"up",    {DpadDir::Up,    ComponentId::DpadUp}},
            {"down",  {DpadDir::Down,  ComponentId::DpadDown}},
            {"left",  {DpadDir::Left,  ComponentId::DpadLeft}},
            {"right", {DpadDir::Right, ComponentId::DpadRight}},
        };
        const json* remapJson  = (c.contains("dpad_remap")  && c["dpad_remap"].is_object())
                                  ? &c["dpad_remap"] : nullptr;
        const json* actionJson = (c.contains("dpad_actions") && c["dpad_actions"].is_object())
                                  ? &c["dpad_actions"] : nullptr;

        for (auto& [dirStr, dc] : kDpadDefaults) {
            std::optional<VirtualTarget> remapVt;
            if (remapJson && remapJson->contains(dirStr)) {
                const auto& val = (*remapJson)[dirStr];
                if (val.is_string()) {
                    std::string vtStr = val.get<std::string>();
                    if (isStickSlotDir(vtStr)) {
                        if (auto slot = slotStringToStickSlotId(vtStr)) remapVt = VirtualStickSlot{*slot};
                    } else if (auto ddir = dpadRemapNameToDpadDir(vtStr)) {
                        remapVt = VirtualDpadDir{*ddir};
                    } else if (auto bid = virtualNameToButtonId(vtStr)) {
                        remapVt = VirtualButton{*bid};
                    }
                } else if (val.is_object()) {
                    remapVt = buttonActionToVT(parseButtonAction(val));
                }
            }
            std::optional<VirtualTarget> actionVt;
            if (actionJson && actionJson->contains(dirStr))
                actionVt = buttonActionToVT(parseButtonAction((*actionJson)[dirStr]));

            setBase(dc.second, resolveDpadDir(dc.first, {remapVt, actionVt}));
        }
    }

    // ── Triggers ─────────────────────────────────────────────────────────────
    if (c.contains("trigger_actions") && c["trigger_actions"].is_object()) {
        const auto& ta = c["trigger_actions"];
        auto parseTrig = [&](const char* key, TriggerSide side, ComponentId cid) {
            if (!ta.contains(key)) return;
            const auto& t = ta[key];
            ButtonAction simple;
            bool hasSimple = false;
            std::vector<TriggerRange> ranges;
            if (t.is_object() && t.contains("ranges") && t["ranges"].is_array()) {
                for (const auto& r : t["ranges"]) {
                    TriggerRange tr;
                    tr.from = r.value("from", 0.0f);
                    tr.to   = r.value("to",   1.0f);
                    if (r.contains("action")) {
                        tr.action    = parseButtonAction(r["action"]);
                        tr.hasAction = true;
                    }
                    ranges.push_back(tr);
                }
            } else {
                simple   = parseButtonAction(t);
                hasSimple = true;
            }
            setBase(cid, PhysicalTrigger{side,
                buildRangedHalfAxisFromTrigger(simple, hasSimple, ranges)});
        };
        parseTrig("l2", TriggerSide::L, ComponentId::TriggerL);
        parseTrig("r2", TriggerSide::R, ComponentId::TriggerR);
    }

    // ── Axis actions (per-half-axis) ─────────────────────────────────────────
    if (c.contains("axis_actions") && c["axis_actions"].is_object()) {
        auto axisMap = parseAxisActionsJson(c["axis_actions"]);
        for (const auto& [key, action] : axisMap) {
            auto cid    = slotStringToComponentId(key);
            auto slotId = slotStringToStickSlotId(key);
            if (!cid || !slotId) continue;
            setBase(*cid, PhysicalAnalogDir{*slotId, buildRangedHalfAxisFromHalf(action)});
        }
    }

    // ── Whole-axis routing → passthrough components ──────────────────────────
    // For stick/trigger targets: add VirtualPassthrough half-axis components so
    // PhysicalController::process() drives them. Skip targets handled by applyAxesResidual
    // (dpad_x/y, trigger_combined, btn_dir) — those stay in the residual path.
    if (c.contains("axes") && c["axes"].is_object()) {
        for (const auto& [source, axisJson] : c["axes"].items()) {
            if (!axisJson.is_object()) continue;
            std::string target = axisJson.value("target", "");

            auto addAnalogPair = [&](ComponentId pos, ComponentId neg,
                                     StickSlotId sPos, StickSlotId sNeg) {
                size_t ip = static_cast<size_t>(pos), in_ = static_cast<size_t>(neg);
                if (!ctrl.baseLayer[ip]) ctrl.baseLayer[ip] = PhysicalAnalogDir{sPos, {}};
                if (!ctrl.baseLayer[in_]) ctrl.baseLayer[in_] = PhysicalAnalogDir{sNeg, {}};
            };

            if      (target == "left_x")  addAnalogPair(ComponentId::LeftXPos,  ComponentId::LeftXNeg,  StickSlotId::LeftXPos,  StickSlotId::LeftXNeg);
            else if (target == "left_y")  addAnalogPair(ComponentId::LeftYPos,  ComponentId::LeftYNeg,  StickSlotId::LeftYPos,  StickSlotId::LeftYNeg);
            else if (target == "right_x") addAnalogPair(ComponentId::RightXPos, ComponentId::RightXNeg, StickSlotId::RightXPos, StickSlotId::RightXNeg);
            else if (target == "right_y") addAnalogPair(ComponentId::RightYPos, ComponentId::RightYNeg, StickSlotId::RightYPos, StickSlotId::RightYNeg);
            else if (target == "trigger_l") {
                size_t i = static_cast<size_t>(ComponentId::TriggerL);
                if (!ctrl.baseLayer[i]) ctrl.baseLayer[i] = PhysicalTrigger{TriggerSide::L, {}};
            } else if (target == "trigger_r") {
                size_t i = static_cast<size_t>(ComponentId::TriggerR);
                if (!ctrl.baseLayer[i]) ctrl.baseLayer[i] = PhysicalTrigger{TriggerSide::R, {}};
            }
        }
    }

    // ── Touchpad ─────────────────────────────────────────────────────────────
    // Built whenever either an explicit "touchpad" JSON section exists OR a "touch_btn" buttons
    // entry was found above. Controllers saved before MappingModel::save() gained its "touchpad"
    // writer have no such section at all (the DS4's ground-truth dataOffset/maxX/maxY happen to
    // already be TouchpadConfig's compiled-in defaults), so gating on c.contains("touchpad")
    // alone left ComponentId::Touchpad permanently unset and PhysicalTouchpad::process() (and
    // clickTarget) never ran for those controllers.
    if (c.contains("touchpad") || touchClickTarget) {
        TouchpadConfig tpc;
        if (c.contains("touchpad")) {
            const auto& tp = c["touchpad"];
            tpc.enabled     = tp.value("enabled",       false);
            tpc.dataOffset  = tp.value("data_offset",   35);
            tpc.maxX        = tp.value("max_x",         1919);
            tpc.maxY        = tp.value("max_y",         942);
            tpc.surfaceMode = touchpadSurfaceModeFromString(
                tp.value("surface_mode", std::string("unassigned")));
            tpc.analogStickTarget = tp.value("analog_target", std::string{});
            tpc.zoneTemplateId    = tp.value("zone_template_id", std::string{});
            if (tp.contains("zones") && tp["zones"].is_array())
                for (const auto& zj : tp["zones"])
                    tpc.zones.push_back(parseTouchZoneRegion(zj));
            tpc.xMax = tp.value("x_max", 1.0f);
            tpc.yMax = tp.value("y_max", 1.0f);
        }
        PhysicalTouchpad ptp{tpc};
        if (touchClickTarget) ptp.clickTarget = *touchClickTarget;
        setBase(ComponentId::Touchpad, ptp);
    }

    // ── Gyro / Accel ─────────────────────────────────────────────────────────
    if (c.contains("imu") && c["imu"].value("enabled", false)) {
        std::unordered_map<std::string, HalfAxisAction> gyroActions;
        if (c.contains("gyro_actions"))
            gyroActions = parseAxisActionsJson(c.at("gyro_actions"));
        setBase(ComponentId::Gyro, buildImuComponent<PhysicalGyro>(gyroActions));

        std::unordered_map<std::string, HalfAxisAction> accelActions;
        if (c.contains("accel_actions"))
            accelActions = parseAxisActionsJson(c.at("accel_actions"));
        setBase(ComponentId::Accel, buildImuComponent<PhysicalAccel>(accelActions));
    }

    return ctrl;
}

void rebuildPhysicalControllerFromConfig(PhysicalController& pc, const ControllerConfig& cfg) {
    pc.leftStickCalib  = cfg.leftStickCalib;
    pc.rightStickCalib = cfg.rightStickCalib;
    pc.triggerLCalib   = cfg.triggerLCalib;
    pc.triggerRCalib   = cfg.triggerRCalib;

    pc.gyroXCalib  = { cfg.imu.gyroXDeadzone,  cfg.imu.gyroXMax };
    pc.gyroYCalib  = { cfg.imu.gyroYDeadzone,  cfg.imu.gyroYMax };
    pc.gyroZCalib  = { cfg.imu.gyroZDeadzone,  cfg.imu.gyroZMax };
    pc.accelXCalib = { cfg.imu.accelXDeadzone, cfg.imu.accelXMax };
    pc.accelYCalib = { cfg.imu.accelYDeadzone, cfg.imu.accelYMax };
    pc.accelZCalib = { cfg.imu.accelZDeadzone, cfg.imu.accelZMax };
    pc.gyroReplicaScale  = cfg.imu.gyroReplicaScale;
    pc.accelReplicaScale = cfg.imu.accelReplicaScale;

    auto setBase = [&](ComponentId id, std::optional<PhysicalComponent> comp) {
        pc.baseLayer[static_cast<size_t>(id)] = std::move(comp);
    };
    auto slotForSource = [&](const std::string& src) -> std::optional<StickSlotId> {
        for (const auto& [slot, srcs] : cfg.stickSlots)
            if (std::find(srcs.begin(), srcs.end(), src) != srcs.end())
                return slotStringToStickSlotId(slot);
        return std::nullopt;
    };
    auto hasAxisTarget = [&](const char* tgt) {
        for (const auto& [src, m] : cfg.axes)
            if (m.target == tgt) return true;
        return false;
    };

    // Surface cfg (dataOffset/maxX/maxY are Normal-mode-only; surfaceMode/analogStickTarget are
    // profile-overridable via applyProfile(), see ConfigLoader.h) still needs refreshing here on
    // every rebuild — same treatment as the gyro/accel calibration above, and cfg here is already
    // the profile-merged effectiveCfg when a profile is active. Skipping it (as this used to do)
    // left a live edit+save in the Mapeador invisible to the already-running PhysicalController
    // until the app restarted and loadPhysicalControllers() re-parsed controllers.json from
    // scratch: Mouse mode never showed the gap because PadEngine's touchDelta->mouse routing
    // reads cfg->touchpad.surfaceMode directly every frame (PadEngine.cpp, outside the Component
    // System) instead of through this struct, but Analog mode's routing lives inside
    // PhysicalTouchpad::process() and does read it from here.
    if (auto& touchSlot = pc.baseLayer[static_cast<size_t>(ComponentId::Touchpad)];
        touchSlot && std::holds_alternative<PhysicalTouchpad>(*touchSlot)) {
        std::get<PhysicalTouchpad>(*touchSlot).cfg = cfg.touchpad;
    }

    // ── Buttons ──────────────────────────────────────────────────────────────
    // "touch_btn" merges into the existing Touchpad slot's clickTarget below instead of going
    // through setBase(cid, PhysicalButton{...}) — see the matching comment in
    // parsePhysicalController().
    bool touchClickSeen = false;
    std::optional<VirtualTarget> touchClickTarget;
    for (const auto& [bit, action] : cfg.buttons) {
        if (applyButtonComponent(pc, static_cast<uint8_t>(bit), action, touchClickTarget,
                                  /*explicitClear=*/true))
            touchClickSeen = true;
    }
    if (touchClickSeen) {
        auto& touchSlot = pc.baseLayer[static_cast<size_t>(ComponentId::Touchpad)];
        if (touchSlot && std::holds_alternative<PhysicalTouchpad>(*touchSlot)) {
            std::get<PhysicalTouchpad>(*touchSlot).clickTarget =
                touchClickTarget.value_or(VirtualTarget{VirtualPassthrough{}});
        } else {
            // Slot wasn't built yet (defensive — parsePhysicalController() builds it whenever
            // a touch_btn entry exists, same condition as touchClickSeen here).
            PhysicalTouchpad ptp{cfg.touchpad};
            ptp.clickTarget = touchClickTarget.value_or(VirtualTarget{VirtualPassthrough{}});
            touchSlot = ptp;
        }
    }

    // ── Dpad ─────────────────────────────────────────────────────────────────
    // Same layering as parsePhysicalController()'s dpad block (see resolveDpadDir), fed from
    // ControllerConfig's already-split fields instead of raw JSON.
    if (!cfg.dpad.empty()) {
        static const struct { const char* name; DpadDir dir; ComponentId cid; } kDirs[] = {
            {"up",    DpadDir::Up,    ComponentId::DpadUp},
            {"down",  DpadDir::Down,  ComponentId::DpadDown},
            {"left",  DpadDir::Left,  ComponentId::DpadLeft},
            {"right", DpadDir::Right, ComponentId::DpadRight},
        };
        for (const auto& d : kDirs) {
            std::optional<VirtualTarget> slotVt;
            if (auto slot = slotForSource(std::string("dpad_") + d.name))
                slotVt = VirtualStickSlot{*slot};

            std::optional<VirtualTarget> remapVt;
            if (auto it = cfg.dpadRemap.find(d.name); it != cfg.dpadRemap.end()) {
                if (auto ddir = dpadRemapNameToDpadDir(it->second)) remapVt = VirtualDpadDir{*ddir};
                else if (auto bid = virtualNameToButtonId(it->second)) remapVt = VirtualButton{*bid};
            }

            std::optional<VirtualTarget> actionVt;
            if (auto it = cfg.dpadActions.find(d.name); it != cfg.dpadActions.end())
                actionVt = buttonActionToVT(it->second);

            setBase(d.cid, resolveDpadDir(d.dir, {slotVt, remapVt, actionVt}));
        }
    }

    // ── Triggers ─────────────────────────────────────────────────────────────
    auto rebuildTrig = [&](TriggerSide side, ComponentId cid, const char* src,
                           const char* axisTarget, const ButtonAction& act, bool hasAct,
                           const std::vector<TriggerRange>& ranges) {
        if (auto slot = slotForSource(src)) {
            RangedHalfAxis rha;
            rha.ranges.push_back({0.0f, 1.0f, VirtualStickSlot{*slot}});
            setBase(cid, PhysicalTrigger{side, std::move(rha)});
            return;
        }
        if (hasAct || !ranges.empty()) {
            setBase(cid, PhysicalTrigger{side, buildRangedHalfAxisFromTrigger(act, hasAct, ranges)});
            return;
        }
        // No action: passthrough if the controller has a physical trigger axis.
        if (hasAxisTarget(axisTarget)) setBase(cid, PhysicalTrigger{side, {}});
        else                           setBase(cid, std::nullopt);
    };
    rebuildTrig(TriggerSide::L, ComponentId::TriggerL, "l2", "trigger_l",
                cfg.triggerLAction, cfg.triggerLHasAction, cfg.triggerLRanges);
    rebuildTrig(TriggerSide::R, ComponentId::TriggerR, "r2", "trigger_r",
                cfg.triggerRAction, cfg.triggerRHasAction, cfg.triggerRRanges);

    // ── Analog dirs (axis_actions / whole-axis passthrough) ──────────────────
    static const struct {
        const char* key; const char* axis; ComponentId cid; StickSlotId slot;
    } kHalves[] = {
        {"left_x_pos",  "left_x",  ComponentId::LeftXPos,  StickSlotId::LeftXPos},
        {"left_x_neg",  "left_x",  ComponentId::LeftXNeg,  StickSlotId::LeftXNeg},
        {"left_y_pos",  "left_y",  ComponentId::LeftYPos,  StickSlotId::LeftYPos},
        {"left_y_neg",  "left_y",  ComponentId::LeftYNeg,  StickSlotId::LeftYNeg},
        {"right_x_pos", "right_x", ComponentId::RightXPos, StickSlotId::RightXPos},
        {"right_x_neg", "right_x", ComponentId::RightXNeg, StickSlotId::RightXNeg},
        {"right_y_pos", "right_y", ComponentId::RightYPos, StickSlotId::RightYPos},
        {"right_y_neg", "right_y", ComponentId::RightYNeg, StickSlotId::RightYNeg},
    };
    for (const auto& h : kHalves) {
        auto it = cfg.axis_actions.find(h.key);
        if (it != cfg.axis_actions.end())
            setBase(h.cid, PhysicalAnalogDir{h.slot, buildRangedHalfAxisFromHalf(it->second)});
        else if (hasAxisTarget(h.axis))
            setBase(h.cid, PhysicalAnalogDir{h.slot, {}});   // empty = passthrough
        else
            setBase(h.cid, std::nullopt);
    }

    // ── Gyro / Accel ─────────────────────────────────────────────────────────
    if (cfg.imu.enabled) {
        setBase(ComponentId::Gyro,  buildImuComponent<PhysicalGyro>(cfg.gyro_actions));
        setBase(ComponentId::Accel, buildImuComponent<PhysicalAccel>(cfg.accel_actions));
    } else {
        setBase(ComponentId::Gyro,  std::nullopt);
        setBase(ComponentId::Accel, std::nullopt);
    }
}

std::vector<PhysicalController> loadPhysicalControllers(const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open())
        return {};   // optional file: a missing controllers.json just means "no controllers yet"

    json root = json::parse(f);
    std::vector<PhysicalController> result;
    for (const auto& c : root.at("controllers")) {
        if (c.contains("_") || c.value("source_name", "").empty()) continue;
        result.push_back(parsePhysicalController(c));
    }
    return result;
}

// ---------------------------------------------------------------------------
// Pad layouts
// ---------------------------------------------------------------------------

static float jf(const json& obj, const char* key, float def) {
    return obj.contains(key) ? obj[key].get<float>() : def;
}

std::vector<PadLayout> loadPadLayouts(const std::string& path) {
    std::vector<PadLayout> result;
    std::ifstream f(path);
    if (!f.is_open()) return result;

    json root = json::parse(f);

    auto parseColor4 = [](const json& obj, const char* key,
                          float& r, float& g, float& b, float& a) {
        if (!obj.contains(key) || !obj[key].is_array() || obj[key].size() < 3) return;
        const auto& arr = obj[key];
        r = arr[0].get<float>();
        g = arr[1].get<float>();
        b = arr[2].get<float>();
        a = arr.size() >= 4 ? arr[3].get<float>() : 1.0f;
    };

    for (const auto& j : root.value("layouts", json::array())) {
        PadLayout L;
        L.id = j.value("id", "");
        if (j.contains("canvas")) {
            L.W      = jf(j["canvas"], "W",      L.W);
            L.FrontH = jf(j["canvas"], "FrontH", L.FrontH);
            L.TopH   = jf(j["canvas"], "TopH",   L.TopH);
        }

        for (const auto& cj : j.value("components", json::array())) {
            if (!cj.contains("type")) continue;  // skip comment-only entries

            PadComponent c;
            c.id      = cj.value("id",      "");
            c.view    = cj.value("view",    "top");
            c.type    = cj.value("type",    "");
            c.image   = cj.value("image",   "");
            c.overlay = cj.value("overlay", "");
            c.cx      = jf(cj, "cx", 0.0f);
            c.cy      = jf(cj, "cy", 0.0f);
            c.w       = jf(cj, "w",  0.0f);
            c.h       = jf(cj, "h",  0.0f);
            c.size      = jf(cj, "size",       0.0f);
            c.maxOffset = jf(cj, "max_offset", 0.0f);
            c.threshold = jf(cj, "threshold",  0.05f);

            if (cj.contains("overlay_scale")) {
                const auto& os = cj["overlay_scale"];
                if (os.is_array() && os.size() >= 2) {
                    c.overlayScaleX = os[0].get<float>();
                    c.overlayScaleY = os[1].get<float>();
                } else if (os.is_number()) {
                    c.overlayScaleX = c.overlayScaleY = os.get<float>();
                }
            }

            c.state      = cj.value("state",        "");
            c.stateX     = cj.value("state_x",      "");
            c.stateY     = cj.value("state_y",      "");
            c.stateZ     = cj.value("state_z",      "");
            c.stateClick = cj.value("state_click",  "");
            c.stateUp    = cj.value("state_up",     "");
            c.stateDown  = cj.value("state_down",   "");
            c.stateLeft  = cj.value("state_left",   "");
            c.stateRight = cj.value("state_right",  "");
            c.imageUp    = cj.value("image_up",     "");
            c.imageDown  = cj.value("image_down",   "");
            c.imageLeft  = cj.value("image_left",   "");
            c.imageRight = cj.value("image_right",  "");

            parseColor4(cj, "color",                c.colorR,         c.colorG,         c.colorB,         c.colorA);
            parseColor4(cj, "active_color",         c.activeColorR,   c.activeColorG,   c.activeColorB,   c.activeColorA);
            parseColor4(cj, "overlay_color",        c.ovColorR,       c.ovColorG,       c.ovColorB,       c.ovColorA);
            parseColor4(cj, "active_overlay_color", c.activeOvColorR, c.activeOvColorG, c.activeOvColorB, c.activeOvColorA);

            L.components.push_back(std::move(c));
        }
        result.push_back(std::move(L));
    }
    return result;
}

const PadLayout* findLayout(const std::vector<PadLayout>& layouts, const std::string& id) {
    for (const auto& L : layouts)
        if (L.id == id) return &L;
    return nullptr;
}

void savePadLayouts(const std::string& path, const std::vector<PadLayout>& layouts) {
    auto writeColor4 = [](json& obj, const char* key, float r, float g, float b, float a) {
        obj[key] = json::array({ r, g, b, a });
    };

    json root;
    json jarr = json::array();

    for (const auto& L : layouts) {
        json jl;
        jl["id"]     = L.id;
        jl["canvas"] = json{ {"W", L.W}, {"FrontH", L.FrontH}, {"TopH", L.TopH} };

        json jcomps = json::array();
        for (const auto& c : L.components) {
            json jc;
            if (!c.id.empty())  jc["id"]   = c.id;
            jc["view"]  = c.view;
            jc["type"]  = c.type;

            if (!c.image.empty())    jc["image"]   = c.image;
            if (!c.overlay.empty())  jc["overlay"]  = c.overlay;

            jc["cx"] = c.cx;
            jc["cy"] = c.cy;

            if (c.w         != 0.0f)  jc["w"]          = c.w;
            if (c.h         != 0.0f)  jc["h"]          = c.h;
            if (c.size      != 0.0f)  jc["size"]        = c.size;
            if (c.maxOffset != 0.0f)  jc["max_offset"]  = c.maxOffset;
            if (c.threshold != 0.05f) jc["threshold"]   = c.threshold;

            if (c.overlayScaleX != 1.0f || c.overlayScaleY != 1.0f) {
                if (c.overlayScaleX == c.overlayScaleY)
                    jc["overlay_scale"] = c.overlayScaleX;
                else
                    jc["overlay_scale"] = json::array({ c.overlayScaleX, c.overlayScaleY });
            }

            if (!c.state.empty())      jc["state"]       = c.state;
            if (!c.stateX.empty())     jc["state_x"]     = c.stateX;
            if (!c.stateY.empty())     jc["state_y"]     = c.stateY;
            if (!c.stateZ.empty())     jc["state_z"]     = c.stateZ;
            if (!c.stateClick.empty()) jc["state_click"]  = c.stateClick;
            if (!c.stateUp.empty())    jc["state_up"]    = c.stateUp;
            if (!c.stateDown.empty())  jc["state_down"]  = c.stateDown;
            if (!c.stateLeft.empty())  jc["state_left"]  = c.stateLeft;
            if (!c.stateRight.empty()) jc["state_right"] = c.stateRight;

            if (!c.imageUp.empty())    jc["image_up"]    = c.imageUp;
            if (!c.imageDown.empty())  jc["image_down"]  = c.imageDown;
            if (!c.imageLeft.empty())  jc["image_left"]  = c.imageLeft;
            if (!c.imageRight.empty()) jc["image_right"] = c.imageRight;

            writeColor4(jc, "color", c.colorR, c.colorG, c.colorB, c.colorA);
            if (c.type == "button" || c.type == "stick" || c.type == "dpad" || c.type == "analog_dpad") {
                writeColor4(jc, "active_color",
                            c.activeColorR, c.activeColorG, c.activeColorB, c.activeColorA);
                if (c.type == "button") {
                    writeColor4(jc, "overlay_color",
                                c.ovColorR, c.ovColorG, c.ovColorB, c.ovColorA);
                    writeColor4(jc, "active_overlay_color",
                                c.activeOvColorR, c.activeOvColorG, c.activeOvColorB, c.activeOvColorA);
                }
            }

            jcomps.push_back(std::move(jc));
        }
        jl["components"] = std::move(jcomps);
        jarr.push_back(std::move(jl));
    }

    root["layouts"] = std::move(jarr);

    std::ofstream f(path);
    if (!f.is_open())
        throw std::runtime_error("Cannot write pad_layouts: " + path);
    f << root.dump(4) << '\n';
}
