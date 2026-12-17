#include "config/ConfigLoader.h"
#include "config/ControllerEntryWriter.h"
#include "input/ControllerConfig.h"
#include "ui/PadLayout.h"
#include "nlohmann/json.hpp"
#include <fstream>
#include <cstdio>
#include <catch2/catch_amalgamated.hpp>

TEST_CASE("loadControllerConfigs returns empty for nonexistent file", "[ConfigLoader]") {
    // A missing controllers.json is not an error: it means "no controllers yet".
    // Changed in v0.18 (used to throw) so a clean install starts without a "Config error".
    auto result = loadControllerConfigs("__nonexistent_abc__.json");
    REQUIRE(result.empty());
}

TEST_CASE("loadControllerConfigs parses empty controllers array", "[ConfigLoader]") {
    const std::string path = "test_tmp_controllers_empty.json";
    { std::ofstream f(path); f << R"({"controllers": []})"; }
    auto result = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(result.empty());
}

TEST_CASE("loadControllerConfigs parses one controller", "[ConfigLoader]") {
    const std::string path = "test_tmp_controllers_one.json";
    { std::ofstream f(path); 
      f << R"({
        "controllers": [{
          "config_id": "test-controller",
          "ids": [ { "vid": "0x1234", "pid": "0x5678" } ],
          "source_name": "TestController",
          "mode": "x",
          "buttons": {
            "1": "A"
          },
          "axes": {},
          "axis_actions": {},
          "dpad_remap": {},
          "dpad_actions": {},
          "stick_slots": {}
        }]
      })"; }
    auto result = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(result.size() == 1);
    const auto& cfg = result[0];
    REQUIRE(cfg.config_id == "test-controller");
    REQUIRE(cfg.ids.size() == 1);
    REQUIRE(cfg.ids[0].vid == 0x1234);
    REQUIRE(cfg.ids[0].pid == 0x5678);
    REQUIRE(cfg.source_name == "TestController");
    REQUIRE(cfg.mode == "x");
    REQUIRE(cfg.buttons.size() == 1);
    REQUIRE(cfg.buttons.at(1).name == "A");
}

TEST_CASE("loadControllerConfigs: protocol defaults to empty (by hardware) and reads an explicit one",
          "[ConfigLoader]") {
    // Every existing entry has no "protocol" field — it must mean "pick by VID/PID", not force one.
    const std::string path = "test_tmp_controllers_protocol.json";
    { std::ofstream f(path);
      f << R"({
        "controllers": [
          { "config_id": "no-protocol", "ids": [ { "vid": "054C", "pid": "09CC" } ],
            "source_name": "NoProtocol", "mode": "hid", "buttons": {}, "axes": {} },
          { "config_id": "with-protocol", "ids": [ { "vid": "054C", "pid": "0CE6" } ],
            "source_name": "WithProtocol", "mode": "hid", "buttons": {}, "axes": {}, "protocol": "some_family" }
        ]
      })"; }
    auto result = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(result.size() == 2);
    CHECK(result[0].protocol.empty());
    CHECK(result[1].protocol == "some_family");
    CHECK(ControllerConfig{}.protocol.empty());   // DeviceHub::watch() builds one of these
}

TEST_CASE("loadControllerConfigs throws on an entry without config_id", "[ConfigLoader]") {
    // Required, no fallback (ARCHITECTURE.md "Tarea 6"): an entry nobody can address must fail at
    // load, not later as a silent "config not found".
    const std::string path = "test_tmp_controllers_no_id.json";
    { std::ofstream f(path);
      f << R"({ "controllers": [
          { "ids": [ { "vid": "1234", "pid": "5678" } ], "source_name": "NoId", "mode": "hid",
            "buttons": {}, "axes": {} }
      ]})"; }
    CHECK_THROWS_AS(loadControllerConfigs(path), std::runtime_error);
    std::remove(path.c_str());
}

TEST_CASE("loadControllerConfigs throws on an entry without ids or with an empty list", "[ConfigLoader]") {
    // Required like config_id: an entry with no ids can never be matched to a pad.
    const std::string path = "test_tmp_controllers_no_ids.json";
    SECTION("no ids") {
        std::ofstream f(path);
        f << R"({ "controllers": [
            { "config_id": "no-ids", "source_name": "A", "mode": "hid", "buttons": {}, "axes": {} }
        ]})";
    }
    SECTION("empty ids") {
        std::ofstream f(path);
        f << R"({ "controllers": [
            { "config_id": "empty-ids", "ids": [], "source_name": "A", "mode": "hid", "buttons": {}, "axes": {} }
        ]})";
    }
    CHECK_THROWS_AS(loadControllerConfigs(path), std::runtime_error);
    std::remove(path.c_str());
}

TEST_CASE("loadControllerConfigs throws on a duplicated config_id", "[ConfigLoader]") {
    const std::string path = "test_tmp_controllers_dup_id.json";
    { std::ofstream f(path);
      f << R"({ "controllers": [
          { "config_id": "same", "ids": [ { "vid": "1234", "pid": "5678" } ], "source_name": "A",
            "mode": "hid", "buttons": {}, "axes": {} },
          { "config_id": "same", "ids": [ { "vid": "1234", "pid": "9999" } ], "source_name": "B",
            "mode": "hid", "buttons": {}, "axes": {} }
      ]})"; }
    CHECK_THROWS_AS(loadControllerConfigs(path), std::runtime_error);
    std::remove(path.c_str());
}

TEST_CASE("loadControllerConfigs: mode is optional, \"hid\" means not declared", "[ConfigLoader]") {
    // "mode" used to be the read API ("hid" everywhere); now it is the pad's mode (ARCHITECTURE.md
    // "Tarea 6"). "hid" and a missing key both load as "" (no mode declared).
    const std::string path = "test_tmp_controllers_mode.json";
    { std::ofstream f(path);
      f << R"({ "controllers": [
          { "config_id": "legacy-hid", "ids": [ { "vid": "1234", "pid": "0001" } ], "source_name": "A",
            "mode": "hid", "buttons": {}, "axes": {} },
          { "config_id": "no-mode", "ids": [ { "vid": "1234", "pid": "0002" } ], "source_name": "B",
            "buttons": {}, "axes": {} },
          { "config_id": "d-mode", "ids": [ { "vid": "1234", "pid": "0003" } ], "source_name": "C",
            "mode": "d", "buttons": {}, "axes": {} },
          { "config_id": "s-mode", "ids": [ { "vid": "1234", "pid": "0004" } ], "source_name": "D",
            "mode": "s", "buttons": {}, "axes": {} }
      ]})"; }
    auto result = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(result.size() == 4);
    CHECK(result[0].mode.empty());
    CHECK(result[1].mode.empty());
    CHECK(result[2].mode == "d");
    CHECK(result[3].mode == "s");
}

TEST_CASE("loadControllerConfigs throws on an unknown mode", "[ConfigLoader]") {
    // A typo must fail at load, not read as "no mode" without anyone noticing.
    const std::string path = "test_tmp_controllers_bad_mode.json";
    { std::ofstream f(path);
      f << R"({ "controllers": [
          { "config_id": "bad-mode", "ids": [ { "vid": "1234", "pid": "5678" } ], "source_name": "A",
            "mode": "X", "buttons": {}, "axes": {} }
      ]})"; }
    CHECK_THROWS_AS(loadControllerConfigs(path), std::runtime_error);
    std::remove(path.c_str());
}

TEST_CASE("findConfigById finds the exact entry, even when VID/PID repeat", "[ConfigLoader]") {
    // Pro 2 and Zero 2 in X-mode share 045E:02E0 — only the id tells the entries apart.
    std::vector<ControllerConfig> configs(2);
    configs[0].config_id = "8bitdo-pro-2-x-mode";  configs[0].ids = { { 0x045E, 0x02E0 } };
    configs[1].config_id = "8bitdo-zero-2-x-mode"; configs[1].ids = { { 0x045E, 0x02E0 } };
    CHECK(findConfigById(configs, "8bitdo-zero-2-x-mode") == &configs[1]);
    CHECK(findConfigById(configs, "8bitdo-pro-2-x-mode")  == &configs[0]);
    CHECK(findConfigById(configs, "no-such-id") == nullptr);
    CHECK(findConfigById(configs, "") == nullptr);
}

TEST_CASE("makeConfigId slugs the name", "[ConfigLoader]") {
    CHECK(makeConfigId("8BitDo Zero 2 (D-mode)", {}) == "8bitdo-zero-2-d-mode");
    CHECK(makeConfigId("DualShock 4 v2", {})         == "dualshock-4-v2");
    CHECK(makeConfigId("  --Pad__X--  ", {})         == "pad-x");
    // Non-ASCII bytes (UTF-8 accents) are separators too: the id stays plain ASCII.
    // Split literal: "\xBAblico" would read as one hex escape "\xBAb" (b is a hex digit).
    CHECK(makeConfigId("Mando P\xC3\xBA" "blico", {}) == "mando-p-blico");
    CHECK(makeConfigId("()", {})                     == "controller");
    CHECK(makeConfigId("", {})                       == "controller");
}

TEST_CASE("makeConfigId adds -2, -3... when the slug is taken", "[ConfigLoader]") {
    CHECK(makeConfigId("DualSense", { "dualsense" })                == "dualsense-2");
    CHECK(makeConfigId("DualSense", { "dualsense", "dualsense-2" }) == "dualsense-3");
    CHECK(makeConfigId("DualSense", { "dualsense-2" })              == "dualsense");
}

TEST_CASE("findConfig returns nullptr for empty configs", "[ConfigLoader]") {
    std::vector<ControllerConfig> configs;
    const auto* result = findConfig(configs, 0x1234, 0x5678);
    REQUIRE(result == nullptr);
}

TEST_CASE("findConfig matches exact VID/PID with no discriminators", "[ConfigLoader]") {
    std::vector<ControllerConfig> configs;
    ControllerConfig cfg;
    cfg.config_id = "pad";
    cfg.ids = { { 0x1234, 0x5678 } };
    configs.push_back(cfg);
    const auto* result = findConfig(configs, 0x1234, 0x5678);
    REQUIRE(result != nullptr);
    REQUIRE(result->config_id == "pad");
}

TEST_CASE("findConfig returns nullptr for no matching VID/PID", "[ConfigLoader]") {
    std::vector<ControllerConfig> configs;
    ControllerConfig cfg;
    cfg.ids = { { 0x1234, 0x5678 } };
    configs.push_back(cfg);
    const auto* result = findConfig(configs, 0x9ABC, 0xDEF0);
    REQUIRE(result == nullptr);
}

TEST_CASE("loadMacroLibrary returns empty map for nonexistent file", "[ConfigLoader]") {
    auto result = loadMacroLibrary("__nonexistent_abc__.json");
    REQUIRE(result.empty());
}

TEST_CASE("loadMacroLibrary reads name-to-execution pairs", "[ConfigLoader]") {
    const std::string path = "test_tmp_macros.json";
    { std::ofstream f(path); f << R"({"jump": "A,500,A", "dodge": "B"})"; }
    auto result = loadMacroLibrary(path);
    std::remove(path.c_str());
    REQUIRE(result.size() == 2);
    REQUIRE(result.at("jump") == "A,500,A");
    REQUIRE(result.at("dodge") == "B");
}

TEST_CASE("applyProfile applies button overrides", "[ConfigLoader]") {
    ControllerConfig base;
    base.ids = { { 0x1234, 0x5678 } };
    ButtonAction baseAct;
    baseAct.type = ButtonActionType::VirtualButton;
    baseAct.name = "a"; baseAct.physical = "a";
    base.buttons[1] = baseAct;

    ButtonAction overrideAct;
    overrideAct.type = ButtonActionType::VirtualButton;
    overrideAct.name = "b";
    GameProfile profile;
    profile.buttons["a"] = overrideAct;
    auto result = applyProfile(base, profile);
    REQUIRE(result.buttons.size() == 1);
    REQUIRE(result.buttons.at(1).name == "b");
}

TEST_CASE("applyProfile ignores overrides for virtual button not in controller", "[ConfigLoader]") {
    ControllerConfig base;
    base.ids = { { 0x1234, 0x5678 } };
    ButtonAction baseAct;
    baseAct.type = ButtonActionType::VirtualButton;
    baseAct.name = "a"; baseAct.physical = "a";
    base.buttons[1] = baseAct;

    ButtonAction overrideAct;
    overrideAct.type = ButtonActionType::VirtualButton;
    overrideAct.name = "b";
    GameProfile profile;
    profile.buttons["x"] = overrideAct;
    auto result = applyProfile(base, profile);
    REQUIRE(result.buttons.size() == 1);
    REQUIRE(result.buttons.at(1).name == "a");
}

TEST_CASE("applyProfile applies override via physShort fallback (extra buttons)", "[ConfigLoader]") {
    ControllerConfig base;
    base.ids = { { 0x1234, 0x5678 } };
    ButtonAction baseAct;
    baseAct.type = ButtonActionType::Macro;
    baseAct.name = "fly_macro"; baseAct.physical = "lp";
    base.buttons[5] = baseAct;

    ButtonAction overrideAct;
    overrideAct.type = ButtonActionType::Macro;
    overrideAct.name = "charge_macro";
    GameProfile profile;
    profile.buttons["lp"] = overrideAct;
    auto result = applyProfile(base, profile);
    REQUIRE(result.buttons.size() == 1);
    REQUIRE(result.buttons.at(5).name == "charge_macro");
    REQUIRE(result.buttons.at(5).physical == "lp");
}

TEST_CASE("findProfileButtonBit resolves keys when several buttons share a target", "[ConfigLoader]") {
    auto button = [](const char* physical, const char* target) {
        ButtonAction action;
        action.physical = physical;
        action.name     = target;
        return action;
    };
    ControllerConfig base;
    base.buttons[2]  = button("a", "a");
    base.buttons[5]  = button("l1", "touch_btn");
    base.buttons[6]  = button("r1", "l1");
    base.buttons[14] = button("touch_btn", "a");

    CHECK(findProfileButtonBit(base, "a") == 2);             // not the touch, also sent to A
    CHECK(findProfileButtonBit(base, "touch_btn") == 14);    // not L1, sent to the touch click
    CHECK(findProfileButtonBit(base, "l1") == 6);            // the button that produces L1
    CHECK(findProfileButtonBit(base, "phys:l1") == 5);       // the physical L1
    CHECK(findProfileButtonBit(base, "lp") == -1);
}

TEST_CASE("loadPhysicalControllers returns empty for nonexistent file", "[ConfigLoader]") {
    // Same optional-file contract as loadControllerConfigs (v0.18): no throw on a missing file.
    auto result = loadPhysicalControllers("__nonexistent_abc__.json");
    REQUIRE(result.empty());
}

TEST_CASE("loadPhysicalControllers parses empty controllers array", "[ConfigLoader]") {
    const std::string path = "test_tmp_physical_empty.json";
    { std::ofstream f(path); f << R"({"controllers": []})"; }
    auto result = loadPhysicalControllers(path);
    std::remove(path.c_str());
    REQUIRE(result.empty());
}

TEST_CASE("loadPhysicalControllers parses one controller", "[ConfigLoader]") {
    const std::string path = "test_tmp_physical_one.json";
    { std::ofstream f(path); 
      f << R"({
        "controllers": [{
          "config_id": "test-controller",
          "ids": [ { "vid": "0x1234", "pid": "0x5678" } ],
          "source_name": "TestController",
          "buttons": {
            "1": {"physical": "a", "virtual": "a"}
          },
          "axes": {},
          "axis_actions": {},
          "dpad_remap": {},
          "dpad_actions": {},
          "stick_slots": {}
        }]
      })"; }
    auto result = loadPhysicalControllers(path);
    std::remove(path.c_str());
    REQUIRE(result.size() == 1);
    const auto& ctrl = result[0];
    REQUIRE(ctrl.configId == "test-controller");
    REQUIRE(ctrl.name == "TestController");
    REQUIRE(ctrl.baseLayer[static_cast<size_t>(ComponentId::BtnA)].has_value());
}

TEST_CASE("loadPadLayouts returns empty vector for nonexistent file", "[ConfigLoader]") {
    auto result = loadPadLayouts("__nonexistent_abc__.json");
    REQUIRE(result.empty());
}

TEST_CASE("loadPadLayouts parses one layout", "[ConfigLoader]") {
    const std::string path = "test_tmp_layout_one.json";
    { std::ofstream f(path); 
      f << R"({
        "layouts": [{
          "id": "TestLayout",
          "canvas": {"W": 480, "FrontH": 200, "TopH": 320},
          "components": [
            {
              "type": "button",
              "id": "btnA",
              "state": "a"
            }
          ]
        }]
      })"; }
    auto result = loadPadLayouts(path);
    std::remove(path.c_str());
    REQUIRE(result.size() == 1);
    const auto& layout = result[0];
    REQUIRE(layout.id == "TestLayout");
    REQUIRE(layout.W == 480.0f);
    REQUIRE(layout.FrontH == 200.0f);
    REQUIRE(layout.TopH == 320.0f);
    REQUIRE(layout.components.size() == 1);
    const auto& comp = layout.components[0];
    REQUIRE(comp.type == "button");
    REQUIRE(comp.id == "btnA");
    REQUIRE(comp.state == "a");
}

TEST_CASE("findLayout returns nullptr for nonexistent id", "[ConfigLoader]") {
    std::vector<PadLayout> layouts;
    PadLayout layout;
    layout.id = "TestLayout";
    layouts.push_back(layout);
    const auto* result = findLayout(layouts, "Nonexistent");
    REQUIRE(result == nullptr);
}

TEST_CASE("findLayout finds existing id", "[ConfigLoader]") {
    std::vector<PadLayout> layouts;
    PadLayout layout;
    layout.id = "TestLayout";
    layouts.push_back(layout);
    const auto* result = findLayout(layouts, "TestLayout");
    REQUIRE(result != nullptr);
    REQUIRE(result->id == "TestLayout");
}

TEST_CASE("findConfig prefers a product_name match over the generic entry", "[ConfigLoader]") {
    // Partial and case-insensitive: the entry's product_name only has to appear in the HID name.
    std::vector<ControllerConfig> configs(2);
    configs[0].config_id = "named";   configs[0].ids = { { 0x1234, 0x5678 } };
    configs[0].product_name = "zero 2";
    configs[1].config_id = "generic"; configs[1].ids = { { 0x1234, 0x5678 } };
    const auto* result = findConfig(configs, 0x1234, 0x5678, "8BitDo Zero 2 gamepad");
    REQUIRE(result != nullptr);
    CHECK(result->config_id == "named");
}

TEST_CASE("findConfig falls back to the generic entry when product_name doesn't match", "[ConfigLoader]") {
    std::vector<ControllerConfig> configs(2);
    configs[0].config_id = "named";   configs[0].ids = { { 0x1234, 0x5678 } };
    configs[0].product_name = "Zero 2";
    configs[1].config_id = "generic"; configs[1].ids = { { 0x1234, 0x5678 } };
    const auto* result = findConfig(configs, 0x1234, 0x5678, "8BitDo Pro 2");
    REQUIRE(result != nullptr);
    CHECK(result->config_id == "generic");
}

TEST_CASE("findConfig skips an entry whose product_name doesn't match when there's no generic one",
          "[ConfigLoader]") {
    std::vector<ControllerConfig> configs(1);
    configs[0].config_id = "named"; configs[0].ids = { { 0x1234, 0x5678 } };
    configs[0].product_name = "Zero 2";
    CHECK(findConfig(configs, 0x1234, 0x5678, "8BitDo Pro 2") == nullptr);
    CHECK(findConfig(configs, 0x1234, 0x5678, "") == nullptr);   // no HID name at all
}

// ── ids — one entry, several hardware ids (ARCHITECTURE.md "Tarea 6") ─────────

TEST_CASE("findConfig matches an entry through any of its ids", "[ConfigLoader]") {
    // Zero 2 D-mode: 3230 by BT, 9018 by USB — same entry either way.
    std::vector<ControllerConfig> configs(1);
    configs[0].config_id = "zero-2-d";
    configs[0].ids = { { 0x2DC8, 0x9018 }, { 0x2DC8, 0x3230 } };
    CHECK(findConfig(configs, 0x2DC8, 0x3230) == &configs[0]);
    CHECK(findConfig(configs, 0x2DC8, 0x9018) == &configs[0]);
    CHECK(findConfig(configs, 0x2DC8, 0x1234) == nullptr);
}

TEST_CASE("findConfig: the common product_name applies to every id; an id's own one replaces it",
          "[ConfigLoader]") {
    // 045E:02E0 is shared by Pro 2 and Zero 2 in X-mode: the common name tells them apart. The
    // Pro 2's second id carries its own name, which replaces the common one for that id only.
    std::vector<ControllerConfig> configs(2);
    configs[0].config_id = "pro-2-x"; configs[0].product_name = "8BitDo Pro 2";
    configs[0].ids = { { 0x045E, 0x02E0 }, { 0x045E, 0x028E, "Pro2 USB" } };
    configs[1].config_id = "zero-2-x"; configs[1].product_name = "Zero 2";
    configs[1].ids = { { 0x045E, 0x02E0 } };

    const auto* pro2  = findConfig(configs, 0x045E, 0x02E0, "8BitDo Pro 2");
    const auto* zero2 = findConfig(configs, 0x045E, 0x02E0, "8BitDo Zero 2 gamepad");
    const auto* usb   = findConfig(configs, 0x045E, 0x028E, "Pro2 USB pad");
    REQUIRE(pro2  != nullptr);
    REQUIRE(zero2 != nullptr);
    REQUIRE(usb   != nullptr);
    CHECK(pro2->config_id  == "pro-2-x");
    CHECK(zero2->config_id == "zero-2-x");
    CHECK(usb->config_id   == "pro-2-x");
    CHECK(findConfig(configs, 0x045E, 0x02E0, "Some Xbox pad") == nullptr);
    // The id's own name replaces the common one, it isn't added to it.
    CHECK(findConfig(configs, 0x045E, 0x028E, "8BitDo Pro 2") == nullptr);
}

TEST_CASE("loadControllerConfigs reads ids, each with an optional product_name", "[ConfigLoader]") {
    const std::string path = "test_tmp_controllers_ids.json";
    { std::ofstream f(path);
      f << R"({ "controllers": [
          { "config_id": "zero-2", "source_name": "A", "mode": "hid", "product_name": "Zero 2",
            "ids": [ { "vid": "2DC8", "pid": "9018" },
                     { "vid": "2DC8", "pid": "3230", "product_name": "Zero 2 BT" } ],
            "buttons": {}, "axes": {} }
      ]})"; }
    auto result = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(result.size() == 1);
    CHECK(result[0].product_name == "Zero 2");
    REQUIRE(result[0].ids.size() == 2);
    CHECK(result[0].ids[0].vid == 0x2DC8);
    CHECK(result[0].ids[0].pid == 0x9018);
    CHECK(result[0].ids[0].product_name.empty());
    CHECK(result[0].ids[1].vid == 0x2DC8);
    CHECK(result[0].ids[1].pid == 0x3230);
    CHECK(result[0].ids[1].product_name == "Zero 2 BT");
}

TEST_CASE("loadGameProfile returns empty profile for nonexistent file", "[ConfigLoader]") {
    auto result = loadGameProfile("__nonexistent_abc__.json");
    REQUIRE(result.profile_name.empty());
    REQUIRE(result.buttons.empty());
    REQUIRE(result.axes.empty());
}

TEST_CASE("loadGameProfile reads profile_name from JSON", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile.json";
    { std::ofstream f(path); f << R"({"profile_name": "TestGame", "buttons": {}, "axes": {}})"; }
    auto result = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(result.profile_name == "TestGame");
    REQUIRE(result.buttons.empty());
    REQUIRE(result.axes.empty());
}

TEST_CASE("loadGameProfile leaves section flags false when sections absent", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_flags.json";
    { std::ofstream f(path); f << R"({"profile_name": "G", "buttons": {"a": {"virtual": "b"}}})"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE_FALSE(p.hasAxisActions);
    REQUIRE_FALSE(p.hasDpadRemap);
    REQUIRE_FALSE(p.hasTriggerL);
    REQUIRE_FALSE(p.hasTriggerR);
}

TEST_CASE("loadGameProfile parses axis_actions section", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_aa.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "G",
        "axis_actions": {
            "right_x_pos": { "target": "mouse_x", "speed": 20.0 },
            "right_x_neg": { "target": "mouse_x", "speed": 20.0 },
            "left_y_pos":  { "virtual": "a" }
        }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(p.hasAxisActions);
    REQUIRE(p.axis_actions.size() == 3);
    REQUIRE(p.axis_actions.at("right_x_pos").type == HalfAxisActionType::MouseMove);
    REQUIRE(p.axis_actions.at("right_x_pos").target == "mouse_x");
    REQUIRE(p.axis_actions.at("right_x_pos").speed == 20.0f);
    REQUIRE(p.axis_actions.at("left_y_pos").type == HalfAxisActionType::VirtualButton);
    REQUIRE(p.axis_actions.at("left_y_pos").target == "a");
}

TEST_CASE("loadGameProfile parses dpad_remap section", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_dpad.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "G",
        "dpad_remap": {
            "up":   "a",
            "down": { "type": "keyboard", "keys": ["w"] },
            "left": "right_x_neg"
        }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(p.hasDpadRemap);
    REQUIRE(p.dpadRemap.at("up") == "a");
    REQUIRE(p.dpadActions.at("down").type == ButtonActionType::Keyboard);
    REQUIRE(p.dpadActions.at("down").keys == std::vector<std::string>{"w"});
    REQUIRE(p.dpadSlots.at("left") == "right_x_neg");
}

TEST_CASE("loadGameProfile parses trigger_actions with null tombstone", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_trig.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "G",
        "trigger_actions": {
            "l2": null,
            "r2": { "type": "keyboard", "keys": ["space"] }
        }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(p.hasTriggerL);
    REQUIRE_FALSE(p.triggerLHasAction);
    REQUIRE(p.triggerLRanges.empty());
    REQUIRE(p.hasTriggerR);
    REQUIRE(p.triggerRHasAction);
    REQUIRE(p.triggerRAction.type == ButtonActionType::Keyboard);
}

TEST_CASE("loadGameProfile parses trigger_actions ranges", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_trigranges.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "G",
        "trigger_actions": {
            "l2": { "ranges": [
                { "from": 0.0, "to": 0.5 },
                { "from": 0.5, "to": 1.0, "action": { "virtual": "a" } }
            ]}
        }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(p.hasTriggerL);
    REQUIRE_FALSE(p.triggerLHasAction);
    REQUIRE(p.triggerLRanges.size() == 2);
    REQUIRE_FALSE(p.triggerLRanges[0].hasAction);
    REQUIRE(p.triggerLRanges[1].hasAction);
    REQUIRE(p.triggerLRanges[1].action.name == "a");
}

TEST_CASE("applyProfile replaces axis_actions section entirely", "[ConfigLoader]") {
    ControllerConfig base;
    HalfAxisAction slot; slot.type = HalfAxisActionType::StickSlot; slot.target = "left_x_pos";
    base.axis_actions["left_x_pos"] = slot;

    GameProfile p;
    p.hasAxisActions = true;
    HalfAxisAction mm; mm.type = HalfAxisActionType::MouseMove; mm.target = "mouse_x"; mm.speed = 20.0f;
    p.axis_actions["right_x_pos"] = mm;

    auto result = applyProfile(base, p);
    REQUIRE(result.axis_actions.size() == 1);
    REQUIRE(result.axis_actions.count("left_x_pos") == 0);
    REQUIRE(result.axis_actions.at("right_x_pos").type == HalfAxisActionType::MouseMove);
}

TEST_CASE("applyProfile keeps base axis_actions when profile declares none", "[ConfigLoader]") {
    ControllerConfig base;
    HalfAxisAction slot; slot.type = HalfAxisActionType::StickSlot; slot.target = "left_x_pos";
    base.axis_actions["left_x_pos"] = slot;

    GameProfile p;  // hasAxisActions = false
    auto result = applyProfile(base, p);
    REQUIRE(result.axis_actions.size() == 1);
    REQUIRE(result.axis_actions.at("left_x_pos").type == HalfAxisActionType::StickSlot);
}

TEST_CASE("applyProfile replaces dpad section and rederives stick slots", "[ConfigLoader]") {
    ControllerConfig base;
    base.dpadRemap["down"] = "a";
    base.stickSlots["right_x_pos"].push_back("dpad_up");

    GameProfile p;
    p.hasDpadRemap = true;
    p.dpadRemap["up"]   = "b";
    p.dpadSlots["left"] = "left_x_neg";

    auto result = applyProfile(base, p);
    REQUIRE(result.dpadRemap.size() == 1);
    REQUIRE(result.dpadRemap.at("up") == "b");
    REQUIRE(result.stickSlots.count("right_x_pos") == 0);  // base dpad slot source removed
    REQUIRE(result.stickSlots.at("left_x_neg") == std::vector<std::string>{"dpad_left"});
}

TEST_CASE("applyProfile trigger tombstone resets side to default", "[ConfigLoader]") {
    ControllerConfig base;
    base.triggerLHasAction = true;
    base.triggerLAction.type = ButtonActionType::Keyboard;
    base.triggerLAction.keys = {"space"};

    GameProfile p;
    p.hasTriggerL = true;  // no action, no ranges → tombstone

    auto result = applyProfile(base, p);
    REQUIRE_FALSE(result.triggerLHasAction);
    REQUIRE(result.triggerLRanges.empty());
}

TEST_CASE("applyProfile trigger side targeting a stick slot becomes a slot source", "[ConfigLoader]") {
    ControllerConfig base;
    base.stickSlots["right_y_pos"].push_back("r2");

    GameProfile p;
    p.hasTriggerR = true;
    p.triggerRHasAction = true;
    p.triggerRAction.type = ButtonActionType::VirtualButton;
    p.triggerRAction.name = "left_y_pos";

    auto result = applyProfile(base, p);
    REQUIRE_FALSE(result.triggerRHasAction);
    REQUIRE(result.stickSlots.count("right_y_pos") == 0);  // old r2 slot removed
    REQUIRE(result.stickSlots.at("left_y_pos") == std::vector<std::string>{"r2"});
}

TEST_CASE("applyProfile button override keeps stick slot sources in sync", "[ConfigLoader]") {
    ControllerConfig base;
    base.buttons[2] = ButtonAction{ButtonActionType::VirtualButton, "right_x_pos", "b"};
    base.stickSlots["right_x_pos"].push_back("b");
    base.buttons[3] = ButtonAction{ButtonActionType::VirtualButton, "y", "c"};

    GameProfile p;
    p.buttons["right_x_pos"] = ButtonAction{ButtonActionType::VirtualButton, "x", ""};
    p.buttons["y"]           = ButtonAction{ButtonActionType::VirtualButton, "left_x_pos", ""};

    auto result = applyProfile(base, p);
    REQUIRE(result.buttons.at(2).name == "x");
    REQUIRE(result.stickSlots.count("right_x_pos") == 0);  // old slot source removed
    REQUIRE(result.stickSlots.at("left_x_pos") == std::vector<std::string>{"c"});
}

TEST_CASE("applyProfile axes override matches by stick_id", "[ConfigLoader]") {
    ControllerConfig base;
    AxisMapping m;
    m.target = "right_x"; m.stickId = "right_x";
    base.axes["hid_z"] = m;

    GameProfile p;
    AxisMapping over;
    over.target = "dpad_x"; over.stickId = "right_x";
    p.axes["right_x"] = over;

    auto result = applyProfile(base, p);
    REQUIRE(result.axes.at("hid_z").target == "dpad_x");
}

TEST_CASE("applyProfile axes stick_id match wins over target on remapped base", "[ConfigLoader]") {
    // Base maps the physical left stick to the virtual right stick.
    ControllerConfig base;
    AxisMapping m;
    m.target = "right_x"; m.stickId = "left_x";
    base.axes["hid_x"] = m;

    GameProfile p;
    AxisMapping over;
    over.target = "left_x"; over.stickId = "left_x";  // restore identity for the physical stick
    p.axes["left_x"] = over;

    auto result = applyProfile(base, p);
    REQUIRE(result.axes.at("hid_x").target == "left_x");
}

TEST_CASE("rebuildPhysicalControllerFromConfig syncs analog dirs from axis_actions", "[ConfigLoader]") {
    ControllerConfig cfg;
    AxisMapping ax; ax.target = "right_x"; ax.stickId = "right_x";
    cfg.axes["hid_z"] = ax;
    HalfAxisAction mm; mm.type = HalfAxisActionType::MouseMove; mm.target = "mouse_x"; mm.speed = 20.0f;
    cfg.axis_actions["right_x_pos"] = mm;

    PhysicalController pc;
    rebuildPhysicalControllerFromConfig(pc, cfg);

    const auto& pos = pc.baseLayer[static_cast<size_t>(ComponentId::RightXPos)];
    REQUIRE(pos.has_value());
    const auto* adPos = std::get_if<PhysicalAnalogDir>(&*pos);
    REQUIRE(adPos != nullptr);
    REQUIRE(adPos->axis.ranges.size() == 1);
    REQUIRE(std::holds_alternative<VirtualMouseMove>(adPos->axis.ranges[0].target));

    // Half without an action falls back to axis passthrough (empty ranges).
    const auto& neg = pc.baseLayer[static_cast<size_t>(ComponentId::RightXNeg)];
    REQUIRE(neg.has_value());
    const auto* adNeg = std::get_if<PhysicalAnalogDir>(&*neg);
    REQUIRE(adNeg != nullptr);
    REQUIRE(adNeg->axis.ranges.empty());

    // No axis targets the left stick → no components there.
    REQUIRE_FALSE(pc.baseLayer[static_cast<size_t>(ComponentId::LeftXPos)].has_value());
}

// ── gyro_actions / accel_actions — profile parsing and apply ───────────────────

TEST_CASE("loadGameProfile leaves gyro/accel flags false when sections absent", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_noimu.json";
    { std::ofstream f(path); f << R"({"profile_name": "G"})"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE_FALSE(p.hasGyroActions);
    REQUIRE_FALSE(p.hasAccelActions);
}

TEST_CASE("loadGameProfile parses gyro_actions section", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_gyro.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "G",
        "gyro_actions": {
            "y_pos": { "virtual": "right_x_pos" },
            "y_neg": { "virtual": "right_x_neg" }
        }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(p.hasGyroActions);
    REQUIRE(p.gyro_actions.size() == 2);
    REQUIRE(p.gyro_actions.at("y_pos").type == HalfAxisActionType::StickSlot);
    REQUIRE(p.gyro_actions.at("y_pos").target == "right_x_pos");
}

TEST_CASE("loadGameProfile parses accel_actions section independently of gyro_actions", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_accel.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "G",
        "accel_actions": {
            "x_pos": { "virtual": "a" }
        }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE_FALSE(p.hasGyroActions);
    REQUIRE(p.hasAccelActions);
    REQUIRE(p.accel_actions.at("x_pos").target == "a");
}

TEST_CASE("applyProfile replaces gyro_actions section entirely", "[ConfigLoader]") {
    ControllerConfig base;
    HalfAxisAction baseAct; baseAct.type = HalfAxisActionType::VirtualButton; baseAct.target = "a";
    base.gyro_actions["y_pos"] = baseAct;

    GameProfile p;
    p.hasGyroActions = true;
    HalfAxisAction overrideAct; overrideAct.type = HalfAxisActionType::StickSlot; overrideAct.target = "right_x_pos";
    p.gyro_actions["y_pos"] = overrideAct;

    auto result = applyProfile(base, p);
    REQUIRE(result.gyro_actions.size() == 1);
    REQUIRE(result.gyro_actions.at("y_pos").type == HalfAxisActionType::StickSlot);
}

TEST_CASE("applyProfile keeps base gyro_actions when profile declares none", "[ConfigLoader]") {
    ControllerConfig base;
    HalfAxisAction baseAct; baseAct.type = HalfAxisActionType::VirtualButton; baseAct.target = "a";
    base.gyro_actions["y_pos"] = baseAct;

    GameProfile p;  // hasGyroActions = false
    auto result = applyProfile(base, p);
    REQUIRE(result.gyro_actions.size() == 1);
    REQUIRE(result.gyro_actions.at("y_pos").target == "a");
}

TEST_CASE("applyProfile gyro_actions and accel_actions are independent sections", "[ConfigLoader]") {
    ControllerConfig base;
    base.accel_actions["z_pos"] = HalfAxisAction{};

    GameProfile p;
    p.hasGyroActions = true;
    p.gyro_actions["x_pos"] = HalfAxisAction{};
    // hasAccelActions left false

    auto result = applyProfile(base, p);
    REQUIRE(result.gyro_actions.count("x_pos") == 1);
    REQUIRE(result.accel_actions.count("z_pos") == 1);  // untouched, still base's
}

// ── touch_zone_actions / touch_gesture_actions / touchpad surface_mode — profile parsing and apply ──

TEST_CASE("loadGameProfile leaves touch zone/gesture/surface flags false when sections absent", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_notouch.json";
    { std::ofstream f(path); f << R"({"profile_name": "T"})"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE_FALSE(p.hasTouchZoneActions);
    REQUIRE_FALSE(p.hasTouchGestureActions);
    REQUIRE_FALSE(p.hasTouchSurfaceMode);
    REQUIRE_FALSE(p.hasTouchAnalogTarget);
    REQUIRE_FALSE(p.hasTouchZoneTemplate);
    REQUIRE_FALSE(p.hasTouchZones);
}

TEST_CASE("loadGameProfile parses touch_zone_actions section", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_touchzone.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "T",
        "touch_zone_actions": {
            "n": { "virtual": "a" },
            "s": { "keys": ["l"], "type": "keyboard" }
        }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(p.hasTouchZoneActions);
    REQUIRE(p.touch_zone_actions.size() == 2);
    REQUIRE(p.touch_zone_actions.at("n").type == ButtonActionType::VirtualButton);
    REQUIRE(p.touch_zone_actions.at("n").name == "a");
}

TEST_CASE("loadGameProfile parses touch_gesture_actions section independently of touch_zone_actions", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_touchgesture.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "T",
        "touch_gesture_actions": {
            "up": { "virtual": "l1" }
        }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE_FALSE(p.hasTouchZoneActions);
    REQUIRE(p.hasTouchGestureActions);
    REQUIRE(p.touch_gesture_actions.at("up").name == "l1");
}

TEST_CASE("loadGameProfile parses touchpad.surface_mode only, leaving analog_target flag false", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_touchsurface.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "T",
        "touchpad": { "surface_mode": "gesture" }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(p.hasTouchSurfaceMode);
    REQUIRE(p.touchSurfaceMode == TouchpadSurfaceMode::Gesture);
    REQUIRE_FALSE(p.hasTouchAnalogTarget);
}

TEST_CASE("loadGameProfile parses touchpad.analog_target only, leaving surface_mode flag false", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_touchanalog.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "T",
        "touchpad": { "analog_target": "right" }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE_FALSE(p.hasTouchSurfaceMode);
    REQUIRE(p.hasTouchAnalogTarget);
    REQUIRE(p.touchAnalogStickTarget == "right");
}

TEST_CASE("loadGameProfile parses touchpad.zone_template_id and zones together", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_touchzonetmpl.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "T",
        "touchpad": {
            "zone_template_id": "compass-8",
            "zones": [
                { "id": "n", "shape": "wedge", "angle_from": 247.5, "angle_to": 292.5 },
                { "id": "s", "shape": "wedge", "angle_from": 67.5,  "angle_to": 112.5 }
            ]
        }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(p.hasTouchZoneTemplate);
    REQUIRE(p.touchZoneTemplateId == "compass-8");
    REQUIRE(p.hasTouchZones);
    REQUIRE(p.touchZones.size() == 2);
    REQUIRE(p.touchZones[0].id == "n");
}

TEST_CASE("loadGameProfile parses touchpad.zone_template_id independently of zones", "[ConfigLoader]") {
    const std::string path = "test_tmp_profile_touchzonetmplonly.json";
    { std::ofstream f(path); f << R"({
        "profile_name": "T",
        "touchpad": { "zone_template_id": "cross-x-4" }
    })"; }
    auto p = loadGameProfile(path);
    std::remove(path.c_str());
    REQUIRE(p.hasTouchZoneTemplate);
    REQUIRE(p.touchZoneTemplateId == "cross-x-4");
    REQUIRE_FALSE(p.hasTouchZones);
}

TEST_CASE("applyProfile replaces touch_zone_actions/touch_gesture_actions sections entirely", "[ConfigLoader]") {
    ControllerConfig base;
    ButtonAction baseAct; baseAct.type = ButtonActionType::VirtualButton; baseAct.name = "a";
    base.touchZoneActions["n"] = baseAct;
    base.touchGestureActions["up"] = baseAct;

    GameProfile p;
    p.hasTouchZoneActions = true;
    ButtonAction overrideAct; overrideAct.type = ButtonActionType::VirtualButton; overrideAct.name = "b";
    p.touch_zone_actions["n"] = overrideAct;
    p.hasTouchGestureActions = true;
    p.touch_gesture_actions["down"] = overrideAct;

    auto result = applyProfile(base, p);
    REQUIRE(result.touchZoneActions.size() == 1);
    REQUIRE(result.touchZoneActions.at("n").name == "b");
    REQUIRE(result.touchGestureActions.size() == 1);
    REQUIRE(result.touchGestureActions.count("down") == 1);
}

TEST_CASE("applyProfile keeps base touch_zone_actions/touch_gesture_actions when profile declares none", "[ConfigLoader]") {
    ControllerConfig base;
    ButtonAction baseAct; baseAct.type = ButtonActionType::VirtualButton; baseAct.name = "a";
    base.touchZoneActions["n"] = baseAct;

    GameProfile p;  // hasTouchZoneActions/hasTouchGestureActions = false
    auto result = applyProfile(base, p);
    REQUIRE(result.touchZoneActions.size() == 1);
    REQUIRE(result.touchZoneActions.at("n").name == "a");
}

TEST_CASE("applyProfile merges touchpad surface_mode independently of analog_target", "[ConfigLoader]") {
    ControllerConfig base;
    base.touchpad.surfaceMode = TouchpadSurfaceMode::Mouse;
    base.touchpad.analogStickTarget = "left";

    GameProfile p;
    p.hasTouchSurfaceMode = true;
    p.touchSurfaceMode = TouchpadSurfaceMode::Gesture;
    // hasTouchAnalogTarget left false

    auto result = applyProfile(base, p);
    REQUIRE(result.touchpad.surfaceMode == TouchpadSurfaceMode::Gesture);
    REQUIRE(result.touchpad.analogStickTarget == "left");  // untouched, still base's
}

TEST_CASE("applyProfile keeps base touchpad surfaceMode/analogStickTarget when profile declares neither", "[ConfigLoader]") {
    ControllerConfig base;
    base.touchpad.surfaceMode = TouchpadSurfaceMode::Zones;
    base.touchpad.analogStickTarget = "both";

    GameProfile p;  // hasTouchSurfaceMode/hasTouchAnalogTarget = false
    auto result = applyProfile(base, p);
    REQUIRE(result.touchpad.surfaceMode == TouchpadSurfaceMode::Zones);
    REQUIRE(result.touchpad.analogStickTarget == "both");
}

TEST_CASE("applyProfile replaces zoneTemplateId/zones together when profile declares both", "[ConfigLoader]") {
    ControllerConfig base;
    base.touchpad.zoneTemplateId = "cross-plus-4";
    TouchZoneRegion baseRegion; baseRegion.id = "nw";
    base.touchpad.zones = { baseRegion };

    GameProfile p;
    p.hasTouchZoneTemplate = true;
    p.touchZoneTemplateId = "compass-8";
    p.hasTouchZones = true;
    TouchZoneRegion r1; r1.id = "n"; TouchZoneRegion r2; r2.id = "s";
    p.touchZones = { r1, r2 };

    auto result = applyProfile(base, p);
    REQUIRE(result.touchpad.zoneTemplateId == "compass-8");
    REQUIRE(result.touchpad.zones.size() == 2);
    REQUIRE(result.touchpad.zones[0].id == "n");
}

TEST_CASE("applyProfile keeps base zoneTemplateId/zones when profile declares neither", "[ConfigLoader]") {
    ControllerConfig base;
    base.touchpad.zoneTemplateId = "cross-plus-4";
    TouchZoneRegion baseRegion; baseRegion.id = "nw";
    base.touchpad.zones = { baseRegion };

    GameProfile p;  // hasTouchZoneTemplate/hasTouchZones = false
    auto result = applyProfile(base, p);
    REQUIRE(result.touchpad.zoneTemplateId == "cross-plus-4");
    REQUIRE(result.touchpad.zones.size() == 1);
    REQUIRE(result.touchpad.zones[0].id == "nw");
}

// ── rebuildPhysicalControllerFromConfig — gyro/accel wiring + calibration ──────

TEST_CASE("rebuildPhysicalControllerFromConfig builds Gyro/Accel components when imu is enabled", "[ConfigLoader]") {
    ControllerConfig cfg;
    cfg.imu.enabled = true;

    PhysicalController pc;
    rebuildPhysicalControllerFromConfig(pc, cfg);

    REQUIRE(pc.baseLayer[static_cast<size_t>(ComponentId::Gyro)].has_value());
    REQUIRE(pc.baseLayer[static_cast<size_t>(ComponentId::Accel)].has_value());
}

TEST_CASE("rebuildPhysicalControllerFromConfig clears Gyro/Accel when imu is disabled", "[ConfigLoader]") {
    ControllerConfig cfg;
    cfg.imu.enabled = false;

    PhysicalController pc;
    // Stale components from a previously loaded IMU-equipped controller.
    pc.baseLayer[static_cast<size_t>(ComponentId::Gyro)]  = PhysicalGyro{};
    pc.baseLayer[static_cast<size_t>(ComponentId::Accel)] = PhysicalAccel{};

    rebuildPhysicalControllerFromConfig(pc, cfg);

    REQUIRE_FALSE(pc.baseLayer[static_cast<size_t>(ComponentId::Gyro)].has_value());
    REQUIRE_FALSE(pc.baseLayer[static_cast<size_t>(ComponentId::Accel)].has_value());
}

TEST_CASE("rebuildPhysicalControllerFromConfig copies gyro/accel deadzone+max calibration", "[ConfigLoader]") {
    ControllerConfig cfg;
    cfg.imu.enabled = true;
    cfg.imu.gyroXDeadzone = 0.15f;
    cfg.imu.gyroXMax      = 0.85f;
    cfg.imu.accelZDeadzone = 0.05f;
    cfg.imu.accelZMax      = 0.95f;

    PhysicalController pc;
    rebuildPhysicalControllerFromConfig(pc, cfg);

    REQUIRE(pc.gyroXCalib.deadzone  == Catch::Approx(0.15f));
    REQUIRE(pc.gyroXCalib.max       == Catch::Approx(0.85f));
    REQUIRE(pc.accelZCalib.deadzone == Catch::Approx(0.05f));
    REQUIRE(pc.accelZCalib.max      == Catch::Approx(0.95f));
}

TEST_CASE("gyro/accel replica scales load into ImuConfig and reach the PhysicalController", "[ConfigLoader][Ds4Replica]") {
    const std::string path = "test_tmp_replica_scale.json";
    { std::ofstream f(path); f << R"({
        "controllers": [
            { "config_id": "with-scale", "ids": [ { "vid": "0x1234", "pid": "0x0001" } ],
              "source_name": "A", "mode": "hid", "buttons": {}, "axes": {},
              "imu": { "enabled": true, "gyro_replica_scale": 0.0, "accel_replica_scale": 2.0 } },
            { "config_id": "default-scale", "ids": [ { "vid": "0x1234", "pid": "0x0002" } ],
              "source_name": "B", "mode": "hid", "buttons": {}, "axes": {},
              "imu": { "enabled": true } }
        ]
    })"; }

    auto configs = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(configs.size() == 2);
    REQUIRE(configs[0].imu.gyroReplicaScale  == Catch::Approx(0.0f));   // gyro excluded
    REQUIRE(configs[0].imu.accelReplicaScale == Catch::Approx(2.0f));
    REQUIRE(configs[1].imu.gyroReplicaScale  == Catch::Approx(1.0f));   // DS4 units by default
    REQUIRE(configs[1].imu.accelReplicaScale == Catch::Approx(1.0f));

    PhysicalController pc;
    rebuildPhysicalControllerFromConfig(pc, configs[0]);
    REQUIRE(pc.gyroReplicaScale  == Catch::Approx(0.0f));
    REQUIRE(pc.accelReplicaScale == Catch::Approx(2.0f));
}

TEST_CASE("saveCalibration keeps hand-edited replica scales", "[ConfigLoader][Ds4Replica]") {
    const std::string path = "test_tmp_savecalib_replica_scale.json";
    { std::ofstream f(path); f << R"({
        "controllers": [{
            "config_id": "test-controller",
            "ids": [ { "vid": "0x1234", "pid": "0x5678" } ],
            "source_name": "TestController",
            "mode": "hid",
            "buttons": {},
            "axes": {},
            "imu": { "enabled": true, "gyro_replica_scale": 0.5, "accel_replica_scale": 2.0 }
        }]
    })"; }

    saveCalibration(path, "test-controller", {}, {}, {}, {}, ImuConfig{}, TouchpadConfig{}, {});

    auto configs = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(configs.size() == 1);
    REQUIRE(configs[0].imu.gyroReplicaScale  == Catch::Approx(0.5f));
    REQUIRE(configs[0].imu.accelReplicaScale == Catch::Approx(2.0f));
}

TEST_CASE("rebuildPhysicalControllerFromConfig copies stick/trigger calibration", "[ConfigLoader]") {
    ControllerConfig cfg;
    cfg.leftStickCalib = {0.1f, 0.9f};
    cfg.triggerRCalib  = {0.2f, 0.8f};

    PhysicalController pc;
    rebuildPhysicalControllerFromConfig(pc, cfg);

    REQUIRE(pc.leftStickCalib.deadzone == Catch::Approx(0.1f));
    REQUIRE(pc.leftStickCalib.max      == Catch::Approx(0.9f));
    REQUIRE(pc.triggerRCalib.deadzone  == Catch::Approx(0.2f));
    REQUIRE(pc.triggerRCalib.max       == Catch::Approx(0.8f));
}

// ── saveCalibration ─────────────────────────────────────────────────────────────

static void writeBaseControllerFile(const std::string& path) {
    std::ofstream f(path);
    f << R"({
        "controllers": [{
            "config_id": "test-controller",
            "ids": [ { "vid": "0x1234", "pid": "0x5678" } ],
            "source_name": "TestController",
            "mode": "hid",
            "buttons": {},
            "axes": { "hid_x": { "target": "left_x" } },
            "axis_actions": {},
            "dpad_remap": {},
            "dpad_actions": {},
            "stick_slots": {},
            "imu": { "enabled": true }
        }]
    })";
}

TEST_CASE("saveCalibration round-trips stick, trigger and imu deadzone/max", "[ConfigLoader]") {
    const std::string path = "test_tmp_savecalib_roundtrip.json";
    writeBaseControllerFile(path);

    StickCalibration   left{0.11f, 0.88f}, right{0.05f, 0.95f};
    TriggerCalibration trigL{0.2f, 0.8f}, trigR{0.3f, 0.7f};
    ImuConfig          imu;
    imu.gyroXDeadzone = 0.12f; imu.gyroXMax = 0.9f;
    imu.accelZDeadzone = 0.02f; imu.accelZMax = 0.98f;

    saveCalibration(path, "test-controller", left, right, trigL, trigR, imu, TouchpadConfig{}, {});

    auto configs = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(configs.size() == 1);
    const auto& cfg = configs[0];
    REQUIRE(cfg.leftStickCalib.deadzone  == Catch::Approx(0.11f));
    REQUIRE(cfg.leftStickCalib.max       == Catch::Approx(0.88f));
    REQUIRE(cfg.rightStickCalib.deadzone == Catch::Approx(0.05f));
    REQUIRE(cfg.triggerLCalib.max        == Catch::Approx(0.8f));
    REQUIRE(cfg.triggerRCalib.deadzone   == Catch::Approx(0.3f));
    REQUIRE(cfg.imu.gyroXDeadzone        == Catch::Approx(0.12f));
    REQUIRE(cfg.imu.gyroXMax             == Catch::Approx(0.9f));
    REQUIRE(cfg.imu.accelZDeadzone       == Catch::Approx(0.02f));
    REQUIRE(cfg.imu.accelZMax            == Catch::Approx(0.98f));
}

TEST_CASE("saveCalibration round-trips touch max", "[ConfigLoader]") {
    const std::string path = "test_tmp_savecalib_touch.json";
    { std::ofstream f(path); f << R"({
        "controllers": [{
            "config_id": "test-controller",
            "ids": [ { "vid": "0x1234", "pid": "0x5678" } ],
            "source_name": "TestController",
            "mode": "hid",
            "buttons": {},
            "axes": {},
            "axis_actions": {},
            "dpad_remap": {},
            "dpad_actions": {},
            "stick_slots": {},
            "touchpad": { "enabled": true, "data_offset": 35, "max_x": 1919, "max_y": 942 }
        }]
    })"; }

    TouchpadConfig touch;
    touch.xMax = 1.15f;
    touch.yMax = 1.1f;

    saveCalibration(path, "test-controller", {}, {}, {}, {}, ImuConfig{}, touch, {});

    auto configs = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(configs.size() == 1);
    REQUIRE(configs[0].touchpad.xMax == Catch::Approx(1.15f));
    REQUIRE(configs[0].touchpad.yMax == Catch::Approx(1.1f));
    // data_offset/max_x/max_y round-trip untouched — saveCalibration only ever writes the
    // max keys into the existing "touchpad" object.
    REQUIRE(configs[0].touchpad.dataOffset == 35);
    REQUIRE(configs[0].touchpad.maxX       == 1919);
}

TEST_CASE("saveCalibration does not create an imu block on a no-IMU controller", "[ConfigLoader]") {
    // Like an X-mode pad: no "imu" section. Saving its stick calibration must not leave a stub
    // "imu" object of defaults behind.
    const std::string path = "test_tmp_savecalib_noimu.json";
    { std::ofstream f(path); f << R"({
        "controllers": [{
            "config_id": "test-controller", "ids": [ { "vid": "0x1234", "pid": "0x5678" } ],
            "source_name": "TestController", "mode": "hid", "buttons": {}, "axes": {}
        }]
    })"; }

    saveCalibration(path, "test-controller", {0.3f, 1.0f}, {}, {}, {}, ImuConfig{}, TouchpadConfig{}, {});

    nlohmann::json saved;
    { std::ifstream in(path); saved = nlohmann::json::parse(in); }
    std::remove(path.c_str());
    const auto& ctrl = saved["controllers"][0];
    REQUIRE_FALSE(ctrl.contains("imu"));
    REQUIRE(ctrl["stick_calibration"]["left"]["deadzone"].get<float>() == Catch::Approx(0.3f));
}

TEST_CASE("saveCalibration writes per-axis invert flags", "[ConfigLoader]") {
    const std::string path = "test_tmp_savecalib_invert.json";
    writeBaseControllerFile(path);

    ImuConfig imu;
    imu.gyroYInvert  = true;
    imu.accelXInvert = true;

    saveCalibration(path, "test-controller", {}, {}, {}, {}, imu, TouchpadConfig{}, {});

    auto configs = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(configs[0].imu.gyroYInvert  == true);
    REQUIRE(configs[0].imu.gyroXInvert  == false);
    REQUIRE(configs[0].imu.accelXInvert == true);
}

TEST_CASE("saveCalibration merges axis invert only for HID keys present in the file", "[ConfigLoader]") {
    const std::string path = "test_tmp_savecalib_axisinvert.json";
    writeBaseControllerFile(path);

    std::vector<std::pair<std::string, bool>> inverts = {
        {"hid_x", true},          // present in the file
        {"hid_nonexistent", true} // absent — must be silently skipped, not throw
    };
    saveCalibration(path, "test-controller", {}, {}, {}, {}, ImuConfig{}, TouchpadConfig{}, inverts);

    auto configs = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(configs[0].axes.at("hid_x").invert == true);
}

TEST_CASE("saveCalibration writes only the entry with that config_id", "[ConfigLoader]") {
    // Twin entries — same VID/PID and same source_name, like the two "8BitDo Zero 2 (D-mode)"
    // ones before they get merged: only the id can tell them apart.
    const std::string path = "test_tmp_savecalib_multi.json";
    { std::ofstream f(path); f << R"({
        "controllers": [
            { "config_id": "twin", "ids": [ { "vid": "0x1234", "pid": "0x5678" } ], "source_name": "Twin",
              "mode": "hid", "buttons": {}, "axes": {}, "axis_actions": {}, "dpad_remap": {},
              "dpad_actions": {}, "stick_slots": {} },
            { "config_id": "twin-2", "ids": [ { "vid": "0x1234", "pid": "0x5678" } ], "source_name": "Twin",
              "mode": "hid", "buttons": {}, "axes": {}, "axis_actions": {}, "dpad_remap": {},
              "dpad_actions": {}, "stick_slots": {} }
        ]
    })"; }

    saveCalibration(path, "twin-2", {0.3f, 1.0f}, {}, {}, {}, ImuConfig{}, TouchpadConfig{}, {});

    auto configs = loadControllerConfigs(path);
    std::remove(path.c_str());
    REQUIRE(configs.size() == 2);
    const auto* first  = findConfigById(configs, "twin");
    const auto* second = findConfigById(configs, "twin-2");
    REQUIRE(first  != nullptr);
    REQUIRE(second != nullptr);
    CHECK(first->leftStickCalib.deadzone  == Catch::Approx(0.0f));
    CHECK(second->leftStickCalib.deadzone == Catch::Approx(0.3f));
}

TEST_CASE("saveCalibration throws when the file has no controllers array", "[ConfigLoader]") {
    const std::string path = "test_tmp_savecalib_nocontrollers.json";
    { std::ofstream f(path); f << R"({"not_controllers": []})"; }

    REQUIRE_THROWS_AS(
        saveCalibration(path, "test-controller", {}, {}, {}, {}, ImuConfig{}, TouchpadConfig{}, {}),
        std::runtime_error);
    std::remove(path.c_str());
}

TEST_CASE("saveCalibration throws when configId is not found", "[ConfigLoader]") {
    const std::string path = "test_tmp_savecalib_notfound.json";
    writeBaseControllerFile(path);

    REQUIRE_THROWS_AS(
        saveCalibration(path, "no-such-controller", {}, {}, {}, {}, ImuConfig{}, TouchpadConfig{}, {}),
        std::runtime_error);
    // The entry's source_name is not a key any more — only config_id is.
    REQUIRE_THROWS_AS(
        saveCalibration(path, "TestController", {}, {}, {}, {}, ImuConfig{}, TouchpadConfig{}, {}),
        std::runtime_error);
    std::remove(path.c_str());
}

// One config with a different analog source on each button: L2 -> A, left stick right -> B,
// gyro x+ -> X, accel x+ -> Y. All of them assigned to the whole travel (no ranges).
static ControllerConfig makeAnalogToButtonConfig() {
    ControllerConfig cfg;
    cfg.imu.enabled = true;
    // Neutral calibration: these tests are about the threshold, not about the sensor's max.
    cfg.imu.gyroXDeadzone  = 0.0f; cfg.imu.gyroXMax  = 1.0f;
    cfg.imu.accelXDeadzone = 0.0f; cfg.imu.accelXMax = 1.0f;
    cfg.triggerLHasAction   = true;
    cfg.triggerLAction.type = ButtonActionType::VirtualButton;
    cfg.triggerLAction.name = "a";
    auto toButton = [](const char* target) {
        HalfAxisAction action;
        action.type   = HalfAxisActionType::VirtualButton;
        action.target = target;
        return action;
    };
    cfg.axis_actions["left_x_pos"] = toButton("b");
    cfg.gyro_actions["x_pos"]      = toButton("x");
    cfg.accel_actions["x_pos"]     = toButton("y");
    return cfg;
}

static GamepadState processAnalogSources(const ControllerConfig& cfg, float value) {
    PhysicalController pc;
    rebuildPhysicalControllerFromConfig(pc, cfg);
    GamepadState physical;
    physical.gyroActive = physical.accelActive = true;
    physical.triggerL = physical.leftX = physical.gyroX = physical.accelX = value;
    GamepadState out;
    pc.process(physical, out);
    return out;
}

TEST_CASE("an analog source on a digital target presses it along its whole travel", "[ConfigLoader][Threshold]") {
    const ControllerConfig cfg = makeAnalogToButtonConfig();

    const GamepadState atRest = processAnalogSources(cfg, 0.05f);
    CHECK_FALSE(atRest.btnA);
    CHECK_FALSE(atRest.btnB);
    CHECK_FALSE(atRest.btnX);
    CHECK_FALSE(atRest.btnY);

    const float value = GENERATE(0.15f, 0.45f, 1.0f);
    CAPTURE(value);
    const GamepadState pushed = processAnalogSources(cfg, value);
    CHECK(pushed.btnA);
    CHECK(pushed.btnB);
    CHECK(pushed.btnX);
    CHECK(pushed.btnY);
}

TEST_CASE("an explicit range keeps its own start on a digital target", "[ConfigLoader][Threshold]") {
    TriggerRange upperHalf;
    upperHalf.from = 0.5f; upperHalf.to = 1.0f; upperHalf.hasAction = true;
    upperHalf.action.type = ButtonActionType::VirtualButton;
    upperHalf.action.name = "a";

    ControllerConfig cfg;
    cfg.triggerLRanges = { upperHalf };
    HalfAxisAction ranged;
    ranged.type = HalfAxisActionType::Ranges;
    upperHalf.action.name = "b";
    ranged.ranges = { upperHalf };
    cfg.axis_actions["left_x_pos"] = ranged;

    const GamepadState below = processAnalogSources(cfg, 0.45f);
    CHECK_FALSE(below.btnA);
    CHECK_FALSE(below.btnB);
    const GamepadState above = processAnalogSources(cfg, 0.55f);
    CHECK(above.btnA);
    CHECK(above.btnB);
}

TEST_CASE("stick drift inside its calibrated deadzone does not press a digital target",
          "[ConfigLoader][Threshold]") {
    ControllerConfig cfg = makeAnalogToButtonConfig();
    cfg.leftStickCalib = {0.2f, 1.0f};

    CHECK_FALSE(processAnalogSources(cfg, 0.18f).btnB);  // past the 0.1 margin, but still deadzone
    CHECK(processAnalogSources(cfg, 0.35f).btnB);
}

TEST_CASE("rebuildPhysicalControllerFromConfig resets cleared trigger to passthrough", "[ConfigLoader]") {
    ControllerConfig cfg;
    AxisMapping tl; tl.target = "trigger_l";
    cfg.axes["hid_rx"] = tl;

    // Stale component from a previous config: keyboard action on L2.
    PhysicalController pc;
    RangedHalfAxis stale;
    stale.ranges.push_back({0.5f, 1.0f, VirtualKeyboard{}});
    pc.baseLayer[static_cast<size_t>(ComponentId::TriggerL)] = PhysicalTrigger{TriggerSide::L, stale};

    rebuildPhysicalControllerFromConfig(pc, cfg);

    const auto& trig = pc.baseLayer[static_cast<size_t>(ComponentId::TriggerL)];
    REQUIRE(trig.has_value());
    const auto* pt = std::get_if<PhysicalTrigger>(&*trig);
    REQUIRE(pt != nullptr);
    REQUIRE(pt->axis.ranges.empty());  // passthrough again
}

TEST_CASE("rebuildPhysicalControllerFromConfig resolves touch_btn as a virtual button target",
          "[ConfigLoader][Ds4Replica]") {
    ControllerConfig cfg;
    ButtonAction action;
    action.physical = "a";
    action.name     = "touch_btn";
    cfg.buttons[1]  = action;

    PhysicalController pc;
    rebuildPhysicalControllerFromConfig(pc, cfg);

    const auto& slot = pc.baseLayer[static_cast<size_t>(ComponentId::BtnA)];
    REQUIRE(slot.has_value());
    const auto* button = std::get_if<PhysicalButton>(&*slot);
    REQUIRE(button != nullptr);
    const auto* target = std::get_if<VirtualButton>(&button->target);
    REQUIRE(target != nullptr);
    REQUIRE(target->id == ButtonId::Touch);
}

TEST_CASE("loadVirtualPadConfig returns defaults for nonexistent file", "[ConfigLoader]") {
    auto result = loadVirtualPadConfig("__nonexistent_abc__.json");
    REQUIRE(result.xboxVid    == 0x5650);
    REQUIRE(result.xboxPid    == 0x0001);
    REQUIRE(result.directVid  == 0x054C);
    REQUIRE(result.directPid  == 0x05C4);
    REQUIRE(result.outputType == VirtualOutputType::Xbox);
    REQUIRE(result.logLevel   == "info");
    REQUIRE(result.locale     == "en");
}

TEST_CASE("loadVirtualPadConfig parses per-type virtual identities", "[ConfigLoader]") {
    const std::string path = "test_tmp_virtualpad_ids.json";
    { std::ofstream f(path);
      f << R"({
        "virtual_x_vid": "5650",
        "virtual_x_pid": "0001",
        "virtual_direct_vid": "054C",
        "virtual_direct_pid": "0002",
        "output_type": "dualshock"
      })"; }
    auto result = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    REQUIRE(result.xboxVid    == 0x5650);
    REQUIRE(result.xboxPid    == 0x0001);
    REQUIRE(result.directVid  == 0x054C);
    REQUIRE(result.directPid  == 0x0002);   // distinct from the default, proves it parsed
    REQUIRE(result.outputType == VirtualOutputType::DualShock);
}

TEST_CASE("loadVirtualPadConfig maps legacy virtual_vid to the Xbox identity", "[ConfigLoader]") {
    const std::string path = "test_tmp_virtualpad_legacy.json";
    { std::ofstream f(path);
      f << R"({
        "virtual_vid": "ABCD",
        "virtual_pid": "0009"
      })"; }
    auto result = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    REQUIRE(result.xboxVid   == 0xABCD);
    REQUIRE(result.xboxPid   == 0x0009);
    REQUIRE(result.directVid == 0x054C);   // direct identity keeps its default
    REQUIRE(result.directPid == 0x05C4);
}

// ── Mouse speed slider range ───────────────────────────────────────────────────

TEST_CASE("loadVirtualPadConfig parses the mouse speed slider range", "[ConfigLoader]") {
    const std::string path = "test_tmp_virtualpad_mouse_range.json";
    { std::ofstream f(path);
      f << R"({"pad_configurations": {"mouse_speed_min": 200, "mouse_speed_max": 24000}})"; }
    auto result = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    REQUIRE(result.mouseSpeedMin == 200.0f);
    REQUIRE(result.mouseSpeedMax == 24000.0f);
}

TEST_CASE("loadVirtualPadConfig keeps the default mouse speed range for an invalid pair",
          "[ConfigLoader]") {
    const std::string path = "test_tmp_virtualpad_mouse_range_bad.json";
    { std::ofstream f(path);
      f << R"({"pad_configurations": {"mouse_speed_min": 5000, "mouse_speed_max": 1000}})"; }
    auto result = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    REQUIRE(result.mouseSpeedMin == kDefaultMouseSpeedMin);   // min >= max: both ignored
    REQUIRE(result.mouseSpeedMax == kDefaultMouseSpeedMax);
}

// ── output_type parsing: aliases, case, fallback ───────────────────────────────

TEST_CASE("loadVirtualPadConfig parses explicit xbox output_type", "[ConfigLoader]") {
    const std::string path = "test_tmp_outtype_xbox.json";
    { std::ofstream f(path); f << R"({"output_type": "xbox"})"; }
    auto result = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    REQUIRE(result.outputType == VirtualOutputType::Xbox);
}

TEST_CASE("loadVirtualPadConfig accepts all DualShock aliases", "[ConfigLoader]") {
    // The loader treats ds4 / dualshock / dinput / directinput as the same DS4 target.
    const std::string alias = GENERATE("ds4", "dualshock", "dinput", "directinput");
    const std::string path = "test_tmp_outtype_alias.json";
    { std::ofstream f(path); f << "{\"output_type\": \"" << alias << "\"}"; }
    auto result = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    INFO("alias = " << alias);
    REQUIRE(result.outputType == VirtualOutputType::DualShock);
}

TEST_CASE("loadVirtualPadConfig output_type is case-insensitive", "[ConfigLoader]") {
    const std::string value = GENERATE("DualShock", "DS4", "DirectInput");
    const std::string path = "test_tmp_outtype_case.json";
    { std::ofstream f(path); f << "{\"output_type\": \"" << value << "\"}"; }
    auto result = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    INFO("value = " << value);
    REQUIRE(result.outputType == VirtualOutputType::DualShock);
}

TEST_CASE("loadVirtualPadConfig falls back to Xbox for unknown output_type", "[ConfigLoader]") {
    // A typo, an unsupported target, or junk must never throw — it keeps the safe default.
    const std::string value = GENERATE("playstation", "switch", "", "xinput");
    const std::string path = "test_tmp_outtype_unknown.json";
    { std::ofstream f(path); f << "{\"output_type\": \"" << value << "\"}"; }
    auto result = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    INFO("value = " << value);
    REQUIRE(result.outputType == VirtualOutputType::Xbox);
}

// ── saveVirtualPadOutputType: persistence + field preservation ─────────────────

TEST_CASE("saveVirtualPadOutputType creates the file when it does not exist", "[ConfigLoader]") {
    const std::string path = "test_tmp_savetype_new.json";
    std::remove(path.c_str());   // make sure we start from nothing
    saveVirtualPadOutputType(path, VirtualOutputType::DualShock);
    auto reloaded = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    REQUIRE(reloaded.outputType == VirtualOutputType::DualShock);
}

TEST_CASE("saveVirtualPadOutputType writes both target types", "[ConfigLoader]") {
    const std::string path = "test_tmp_savetype_both.json";
    saveVirtualPadOutputType(path, VirtualOutputType::DualShock);
    REQUIRE(loadVirtualPadConfig(path).outputType == VirtualOutputType::DualShock);
    saveVirtualPadOutputType(path, VirtualOutputType::Xbox);
    REQUIRE(loadVirtualPadConfig(path).outputType == VirtualOutputType::Xbox);
    std::remove(path.c_str());
}

TEST_CASE("saveVirtualPadOutputType preserves the other hand-edited fields", "[ConfigLoader]") {
    // Persisting the output type must not wipe the rest of virtualpad.json.
    const std::string path = "test_tmp_savetype_preserve.json";
    { std::ofstream f(path);
      f << R"({
        "virtual_direct_pid": "0002",
        "locale": "es",
        "console": true,
        "output_type": "xbox"
      })"; }
    saveVirtualPadOutputType(path, VirtualOutputType::DualShock);
    auto reloaded = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    REQUIRE(reloaded.outputType == VirtualOutputType::DualShock);   // changed
    REQUIRE(reloaded.directPid  == 0x0002);                         // preserved
    REQUIRE(reloaded.locale     == "es");                           // preserved
    REQUIRE(reloaded.console    == true);                           // preserved
}

TEST_CASE("saveVirtualPadOutputType on a corrupt file still writes the type", "[ConfigLoader]") {
    // A truncated/garbage file is tolerated: the save falls back to an empty object
    // rather than throwing, so the user can always switch targets from the UI.
    const std::string path = "test_tmp_savetype_corrupt.json";
    { std::ofstream f(path); f << "{ this is not valid json"; }
    saveVirtualPadOutputType(path, VirtualOutputType::DualShock);
    auto reloaded = loadVirtualPadConfig(path);
    std::remove(path.c_str());
    REQUIRE(reloaded.outputType == VirtualOutputType::DualShock);
}

TEST_CASE("saveMacroLibrary round-trips through loadMacroLibrary", "[ConfigLoader]") {
    const std::string path = "test_tmp_macrolib_roundtrip.json";
    saveMacroLibrary(path, { { "Hadoken", "CD=30, CDR=50, CR + X=80" }, { "Spin", "(A, B)*UP" } });
    auto lib = loadMacroLibrary(path);
    std::remove(path.c_str());
    REQUIRE(lib.size() == 2);
    CHECK(lib.at("Hadoken") == "CD=30, CDR=50, CR + X=80");
    CHECK(lib.at("Spin") == "(A, B)*UP");
}

TEST_CASE("saveMacroLibrary with an empty list writes an empty library", "[ConfigLoader]") {
    const std::string path = "test_tmp_macrolib_empty.json";
    saveMacroLibrary(path, {});
    auto lib = loadMacroLibrary(path);
    std::remove(path.c_str());
    CHECK(lib.empty());
}

TEST_CASE("saveMacroLibrary throws when the target directory does not exist", "[ConfigLoader]") {
    CHECK_THROWS(saveMacroLibrary("__no_such_dir_abc__/macros.json", { { "A", "A" } }));
}

TEST_CASE("savePadLayouts round-trips canvas, geometry, bindings and colors", "[ConfigLoader]") {
    PadLayout layout;
    layout.id = "RoundTrip";
    layout.W = 500.0f; layout.FrontH = 210.0f; layout.TopH = 330.0f;

    PadComponent btn;
    btn.id = "btnA"; btn.view = "top"; btn.type = "button";
    btn.image = "a.png"; btn.overlay = "a_ov.png";
    btn.overlayScaleX = 0.8f; btn.overlayScaleY = 0.6f;   // non-uniform -> saved as an array
    btn.cx = 100.5f; btn.cy = 50.25f; btn.w = 32.0f; btn.h = 30.0f;
    btn.state = "btnA"; btn.threshold = 0.2f;
    btn.colorR = 0.1f; btn.colorG = 0.2f; btn.colorB = 0.3f; btn.colorA = 0.4f;
    btn.activeColorR = 0.9f;
    btn.ovColorG = 0.5f;
    btn.activeOvColorB = 0.25f;

    PadComponent stick;
    stick.id = "left_stick"; stick.view = "top"; stick.type = "stick";
    stick.size = 40.0f; stick.maxOffset = 12.0f; stick.overlayScaleX = stick.overlayScaleY = 1.5f;
    stick.stateX = "leftX"; stick.stateY = "leftY"; stick.stateClick = "btnL3";

    PadComponent dpad;
    dpad.id = "dpad"; dpad.view = "top"; dpad.type = "dpad";
    dpad.stateUp = "dpadUp"; dpad.stateDown = "dpadDown";
    dpad.stateLeft = "dpadLeft"; dpad.stateRight = "dpadRight";
    dpad.imageUp = "up.png"; dpad.imageRight = "right.png";

    PadComponent gyro;
    gyro.id = "gyro"; gyro.view = "front"; gyro.type = "decoration"; gyro.stateZ = "gyroY";

    layout.components = { btn, stick, dpad, gyro };

    const std::string path = "test_tmp_layouts_roundtrip.json";
    savePadLayouts(path, { layout });
    auto loaded = loadPadLayouts(path);
    std::remove(path.c_str());

    REQUIRE(loaded.size() == 1);
    const PadLayout& L = loaded[0];
    CHECK(L.id == "RoundTrip");
    CHECK(L.W == 500.0f);
    CHECK(L.FrontH == 210.0f);
    CHECK(L.TopH == 330.0f);
    REQUIRE(L.components.size() == 4);

    const PadComponent& b = L.components[0];
    CHECK(b.image == "a.png");
    CHECK(b.overlay == "a_ov.png");
    CHECK(b.overlayScaleX == 0.8f);
    CHECK(b.overlayScaleY == 0.6f);
    CHECK(b.cx == 100.5f);
    CHECK(b.cy == 50.25f);
    CHECK(b.w == 32.0f);
    CHECK(b.h == 30.0f);
    CHECK(b.state == "btnA");
    CHECK(b.threshold == 0.2f);
    CHECK(b.colorR == 0.1f);
    CHECK(b.colorA == 0.4f);
    CHECK(b.activeColorR == 0.9f);
    CHECK(b.ovColorG == 0.5f);
    CHECK(b.activeOvColorB == 0.25f);

    const PadComponent& s = L.components[1];
    CHECK(s.size == 40.0f);
    CHECK(s.maxOffset == 12.0f);
    CHECK(s.overlayScaleX == 1.5f);   // uniform scale saved as a single number
    CHECK(s.overlayScaleY == 1.5f);
    CHECK(s.stateX == "leftX");
    CHECK(s.stateY == "leftY");
    CHECK(s.stateClick == "btnL3");

    const PadComponent& d = L.components[2];
    CHECK(d.stateUp == "dpadUp");
    CHECK(d.stateDown == "dpadDown");
    CHECK(d.stateLeft == "dpadLeft");
    CHECK(d.stateRight == "dpadRight");
    CHECK(d.imageUp == "up.png");
    CHECK(d.imageRight == "right.png");
    CHECK(d.imageDown.empty());

    const PadComponent& g = L.components[3];
    CHECK(g.view == "front");
    CHECK(g.stateZ == "gyroY");
    CHECK(g.threshold == 0.05f);      // default, not written, reloads as default
}

TEST_CASE("savePadLayouts throws when the target directory does not exist", "[ConfigLoader]") {
    CHECK_THROWS(savePadLayouts("__no_such_dir_abc__/pad_layouts.json", {}));
}

// ── putWizardEntry — the wizard saves "all or nothing" ─────────────────────────

TEST_CASE("putWizardEntry replaces the whole entry and keeps only its identity", "[ConfigLoader]") {
    nlohmann::json root = nlohmann::json::parse(R"({ "controllers": [
        { "config_id": "other", "ids": [ { "vid": "1111", "pid": "2222" } ] },
        { "config_id": "pad", "ids": [ { "vid": "2DC8", "pid": "6009" } ], "source_name": "Old name",
          "buttons": { "1": { "physical": "a", "virtual": "b" } },
          "imu": { "enabled": true },
          "stick_calibration": { "left": { "deadzone": 0.1, "max": 1.0 } },
          "trigger_actions": { "l2": { "virtual": "l1" } },
          "touchpad": { "enabled": true, "surface_mode": "zones" } }
    ] })");
    const nlohmann::json otherBefore = root["controllers"][0];
    nlohmann::json entry = { { "ids", nlohmann::json::parse(R"([ { "vid": "2DC8", "pid": "6009" } ])") },
                             { "source_name", "New name" },
                             { "buttons", { { "1", { { "physical", "a" }, { "virtual", "a" } } } } } };

    CHECK(putWizardEntry(root, entry, "pad", "New name") == "pad");

    const auto& controllers = root["controllers"];
    REQUIRE(controllers.size() == 2);
    CHECK(controllers[0] == otherBefore);
    nlohmann::json expected = entry;
    expected["config_id"] = "pad";
    CHECK(controllers[1] == expected);   // no imu/stick_calibration/trigger_actions/touchpad left
}

TEST_CASE("putWizardEntry keeps every id of the entry, not only the one the pad came in by",
          "[ConfigLoader]") {
    // Zero 2 D-mode answers to 3230 (BT) and 9018 (USB); the wizard re-runs with the pad on USB and
    // only knows 9018. The entry's ids and common product_name stay as they were.
    nlohmann::json root = nlohmann::json::parse(R"({ "controllers": [
        { "config_id": "zero-2", "product_name": "Zero 2",
          "ids": [ { "vid": "2DC8", "pid": "3230" }, { "vid": "2DC8", "pid": "9018" } ],
          "buttons": { "1": { "physical": "a", "virtual": "b" } } }
    ] })");
    const nlohmann::json idsBefore = root["controllers"][0]["ids"];
    nlohmann::json entry = { { "ids", nlohmann::json::parse(R"([ { "vid": "2DC8", "pid": "9018" } ])") },
                             { "product_name", "8BitDo Zero 2 gamepad" }, { "source_name", "Zero 2" },
                             { "buttons", { { "1", { { "physical", "a" }, { "virtual", "a" } } } } } };

    CHECK(putWizardEntry(root, entry, "zero-2", "Zero 2") == "zero-2");

    const auto& saved = root["controllers"][0];
    CHECK(saved["ids"] == idsBefore);
    CHECK(saved["product_name"] == "Zero 2");
    CHECK(saved["buttons"] == entry["buttons"]);   // the mapping is the wizard's

    SECTION("an identity key the old entry didn't have is not taken from the wizard") {
        root["controllers"][0].erase("product_name");
        putWizardEntry(root, entry, "zero-2", "Zero 2");
        CHECK_FALSE(root["controllers"][0].contains("product_name"));
    }
}

TEST_CASE("putWizardEntry appends a new entry with a fresh config_id", "[ConfigLoader]") {
    nlohmann::json root = nlohmann::json::parse(R"({ "controllers": [ { "config_id": "my-pad" } ] })");

    SECTION("pad without an entry yet (empty id)") {
        CHECK(putWizardEntry(root, { { "vid", "1234" } }, "", "My Pad") == "my-pad-2");
    }
    SECTION("id no longer in the file") {
        CHECK(putWizardEntry(root, { { "vid", "1234" } }, "gone", "My Pad") == "my-pad-2");
    }
    REQUIRE(root["controllers"].size() == 2);
    CHECK(root["controllers"][1] == nlohmann::json({ { "vid", "1234" }, { "config_id", "my-pad-2" } }));
}

TEST_CASE("putWizardEntry creates the controllers array when the file had none", "[ConfigLoader]") {
    nlohmann::json root;   // missing or unparsable file
    CHECK(putWizardEntry(root, { { "vid", "1234" } }, "", "Pad") == "pad");
    REQUIRE(root["controllers"].is_array());
    CHECK(root["controllers"].size() == 1);
}

// ── splitIdFromEntry — "Separar este mando" ────────────────────────────────────

TEST_CASE("splitIdFromEntry takes the pad's id out and leaves the rest of the entry", "[ConfigLoader]") {
    nlohmann::json root = nlohmann::json::parse(R"({ "controllers": [
        { "config_id": "zero-2",
          "ids": [ { "vid": "2DC8", "pid": "3230" }, { "vid": "2dc8", "pid": "9018" } ],
          "buttons": { "1": { "physical": "a", "virtual": "b" } } }
    ] })");
    nlohmann::json expected = root["controllers"][0];
    expected["ids"] = nlohmann::json::parse(R"([ { "vid": "2DC8", "pid": "3230" } ])");

    CHECK(splitIdFromEntry(root, "zero-2", 0x2DC8, 0x9018));   // lower-case hex matches too
    CHECK(root["controllers"][0] == expected);
}

TEST_CASE("splitIdFromEntry refuses and changes nothing when it can't split", "[ConfigLoader]") {
    nlohmann::json root = nlohmann::json::parse(R"({ "controllers": [
        { "config_id": "pad", "ids": [ { "vid": "2DC8", "pid": "6009" } ] },
        { "config_id": "zero-2",
          "ids": [ { "vid": "2DC8", "pid": "3230" }, { "vid": "2DC8", "pid": "9018" } ] }
    ] })");
    const nlohmann::json before = root;

    SECTION("last id of the entry") { CHECK_FALSE(splitIdFromEntry(root, "pad", 0x2DC8, 0x6009)); }
    SECTION("id not in the entry")  { CHECK_FALSE(splitIdFromEntry(root, "zero-2", 0x2DC8, 0x6009)); }
    SECTION("unknown entry")        { CHECK_FALSE(splitIdFromEntry(root, "gone", 0x2DC8, 0x3230)); }
    SECTION("empty config_id")      { CHECK_FALSE(splitIdFromEntry(root, "", 0x2DC8, 0x3230)); }
    CHECK(root == before);
}

// ── addIdToEntry — "¿Es otra conexión de…?" -> "Usar ese mapeo" ────────────────

TEST_CASE("addIdToEntry adds the pad's id and leaves the mapping", "[ConfigLoader]") {
    nlohmann::json root = nlohmann::json::parse(R"({ "controllers": [
        { "config_id": "zero-2", "product_name": "Zero 2",
          "ids": [ { "vid": "2DC8", "pid": "3230" } ],
          "buttons": { "1": { "physical": "a", "virtual": "b" } } }
    ] })");
    nlohmann::json expected = root["controllers"][0];

    SECTION("HID name contains the common one: no product_name of its own") {
        CHECK(addIdToEntry(root, "zero-2", 0x2DC8, 0x9018, "8BitDo ZERO 2 gamepad"));
        expected["ids"].push_back({ { "vid", "2DC8" }, { "pid", "9018" } });
    }
    SECTION("HID name that doesn't: the id carries it") {
        CHECK(addIdToEntry(root, "zero-2", 0x2DC8, 0x9018, "Other name"));
        expected["ids"].push_back({ { "vid", "2DC8" }, { "pid", "9018" }, { "product_name", "Other name" } });
    }
    SECTION("id already there (letter case aside): unchanged") {
        root["controllers"][0]["ids"][0]["vid"] = "2dc8";
        expected = root["controllers"][0];
        CHECK(addIdToEntry(root, "zero-2", 0x2DC8, 0x3230, "Zero 2"));
    }
    CHECK(root["controllers"][0] == expected);
}

TEST_CASE("addIdToEntry refuses an unknown entry", "[ConfigLoader]") {
    nlohmann::json root = nlohmann::json::parse(R"({ "controllers": [ { "config_id": "pad", "ids": [] } ] })");
    const nlohmann::json before = root;
    CHECK_FALSE(addIdToEntry(root, "gone", 0x2DC8, 0x9018, "Pad"));
    CHECK_FALSE(addIdToEntry(root, "", 0x2DC8, 0x9018, "Pad"));
    CHECK(root == before);
}