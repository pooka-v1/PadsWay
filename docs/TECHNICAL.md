# PadsWay — Technical reference

[Leer en español](TECHNICAL.es.md)

How PadsWay works under the hood, what its files contain and how to edit them by hand. You don't need any of
this for normal use: see the [User manual](MANUAL.md).

**Contents**

- [HID, XInput and DirectInput](#hid-xinput-and-directinput)
- [Engine — what happens under the hood](#engine--what-happens-under-the-hood)
- [Data files](#data-files)
- [Configuration — `virtualpad.json`](#configuration--datavirtualpadjson)
- [DualShock 4 output — motion replica](#dualshock-4-output--motion-replica)
- [Adding a new controller — `controllers.json`](#adding-a-new-controller--datacontrollersjson):
  [axes](#axes), [buttons](#buttons), [actions](#actions), [D-pad, triggers and
  half-axes](#actions-on-the-d-pad-triggers-and-half-axes), [calibration](#calibration-imu-and-touchpad)
- [How to find the mapping of a new controller](#how-to-find-the-mapping-of-a-new-controller)
- [Mouse movement](#mouse-movement--json-format)
- [Game profiles](#game-profiles--json-format)
- [Layouts](#layouts--datapad_layoutsjson) and [state map](#state-map-datastate_mapjson)
- [Touchpad](#touchpad--setting-up-a-new-controller-with-touch)
- [Button map by controller](#button-map-by-controller)
- [Known limitations](#known-limitations)
- [For developers](#for-developers)

---

## HID, XInput and DirectInput

Three names that come up throughout this document:

- **HID** (*Human Interface Device*) is the standard that keyboards, mice and controllers use to talk to the
  system, over USB or Bluetooth. The controller sends packets of bytes (*reports*) and, separately, a
  **descriptor** that explains what is in them: so many buttons, such an axis with such a range. Each piece
  of data is identified by a **page** and a **usage** (e.g. page `0x01`, usage `0x30` = X axis). The
  descriptor doesn't say which button is "A": only that button 1 exists.
- **DirectInput** is Microsoft's old API for controllers. It accepts almost any HID controller, but inherits
  that problem: numbered buttons, each manufacturer with its own order, and the game or the user has to
  configure them.
- **XInput** is the API that arrived with the Xbox 360. It defines a single controller (A, B, X, Y, two
  analog triggers...), so games work without configuring anything. In exchange, it only sees controllers
  that present themselves as an Xbox one, accepts **four** at most and knows nothing about gyroscopes,
  touchpads or extra buttons.

That is where the **modes** of many controllers come from, such as 8BitDo's: the same device presents itself
one way or another depending on how you turn it on. In **D-mode** it is a generic HID controller and usually
shows everything it has; in **X-mode** it passes itself off as an Xbox one and is limited to what that one
has. **S-mode** imitates Switch controllers. To Windows they are different devices, with a different VID/PID
and different button numbers.

PadsWay **reads** controllers over HID and **outputs** a virtual controller from one of the two worlds: Xbox
360 (XInput) or DualShock 4 (HID, visible through DirectInput).

---

## Engine — what happens under the hood

```
physical pad ──► HID reading ──► mapping ──► internal state ──► ViGEmBus ──► game
(hidden by       (or XUSB)       (controllers.json  (Xbox-shaped)     (virtual pad
 HidHide)                         + active profile)                    X360 or DS4)
```

The internal state always has the shape of an Xbox controller, whatever the output. With the DualShock 4
output, the buttons are translated by position in the last step (A → Cross, B → Circle, X → Square, Y →
Triangle) and the gyroscope, accelerometer and touchpad are added. Keys and the mouse don't go through the
virtual controller: they are sent to Windows with `SendInput`.

**Reading**
- PadsWay interprets reports with the controller's own descriptor (Windows' `HidP_*` functions).
- **The DualShock 4 and the DualSense** have their own decoder. Over Bluetooth they start with a short
  report, without sensors or touchpad; PadsWay asks them for the full one and converts it to the format of
  the USB one, so a single configuration works for both connections.
- **Controllers in X-mode over Bluetooth** (8BitDo Pro 2 and Zero 2, for example) go through Windows'
  `xinputhid` filter, which only delivers their HID input to the foreground window. This is the only
  exception to reading over HID: PadsWay reads them through their XUSB interface, the same one XInput uses
  internally, so they keep working while you play.

**Hiding**
- When you activate a controller, HidHide hides it from the rest of the system, Steam included, so that
  games only see the virtual one. PadsWay adds itself to the list of applications that are allowed to see
  it.
- Controllers in X-mode over a cable or a receiver also have a second node, the one XInput reads: it is
  hidden too.
- A program that already had the controller open may take a while to stop seeing it.
- **Release** stops reading the controller and makes it visible again.
- Without HidHide installed PadsWay works just the same, but games see both controllers.

**Ghost controllers.** Windows may keep a Sony controller present over Bluetooth long after you turn it off.
PadsWay asks the Bluetooth stack about the link and ignores the controller if it is down. Steam may keep
showing it: turn Windows' Bluetooth off and on to make it disappear.

---

## Data files

### Where these files are stored

PadsWay can be **installed** (recommended: the installer brings the ViGEmBus and HidHide drivers) or
**unzipped** from a zip (less recommended: you have to install ViGEmBus and HidHide yourself). That is why
the files can be in two different places:

| | What you configure | What comes with the application |
|---|---|---|
| **Installed** | `%LOCALAPPDATA%\PadsWay\data\` | The `data\` folder next to `PadsWay.exe` |
| **Portable** (the zip) | The `data\` folder next to `PadsWay.exe` | The same `data\` folder |
| **From Visual Studio** | The repository's `PadsWay\data\`, if you [create `portable.txt`](#running-from-source) | The repository's `PadsWay\data\` |

Outside `data\` there are only two folders. `logs\` is next to the `data\` where your own things are saved.
`images\` is always next to the one that comes with the application, and contains its images and the designs
you add.

What decides it is an empty file, `portable.txt`: if it is next to the `data\` folder, everything is saved
there; if not, your things go to `%LOCALAPPDATA%`. The zip includes it and the installer doesn't. The
installed version keeps the two things apart because Windows doesn't allow writing to places like `Program
Files`; for the same reason, don't unzip the zip there.

### What you configure

PadsWay writes these files when you save something:

| File | Contents |
|---|---|
| `data/controllers.json` | The configured controllers, with what the Mapper and Calibration save |
| `data/profiles/` | Game profiles, one JSON per profile |
| `data/macros.json` | Macro library |
| `data/pad_layouts.json` | The layouts: which elements each controller has (buttons, sticks, D-pad...), where each one goes and which image it is drawn with |
| `data/virtualpad.json` | General configuration |
| `data/touch_zone_templates.json` | Templates for the touchpad's Zones mode |
| `logs/padsway.log` | Log: 1 MB per file, the latest ones are kept |

**Editing by hand**: close PadsWay first. The configuration is read at startup, and saving from the app
rewrites the file, so a change made while it is open can be lost. The JSON files don't allow comments.

### What comes with the application

PadsWay only reads these files, it never modifies them:

| File | Contents |
|---|---|
| `data/known_controllers.json` | Known VID/PIDs; the wizard proposes the mode based on it |
| `data/state_map.json` | What the wizard asks for with each layout element |
| `data/strings/strings_*.json` | The interface texts, one file per language |
| `data/bots/` | Bots (`.dll`). You create the folder yourself |
| `images/` | Images for the layouts and the interface, and [the ones you add](MANUAL.md#before-you-start--your-own-images) |

### Going back to the factory configuration

You lose whatever you had in that file: keep a copy first. Macros and profiles have no factory version; if
you delete them, they don't come back.

- **Installed**: delete the file you want to restore from `%LOCALAPPDATA%\PadsWay\data\` and start PadsWay,
  which puts it back. This works for `controllers.json`, `pad_layouts.json`, `virtualpad.json` and
  `touch_zone_templates.json`: the factory copy of those four is in the `data` folder next to `PadsWay.exe`.
  Don't edit that copy: it has no effect as long as yours exists.
- **Portable**: take the file you want to restore out of the zip again.

---

## Configuration — `data/virtualpad.json`

| Key | If missing | What it does |
|---|---|---|
| `output_type` | `"xbox"` | Virtual controller: `"xbox"` or `"dualshock"`. It is what you choose on the Engine tab. `"xinput"`, and `"ds4"` / `"dinput"` / `"directinput"`, also work; any other value counts as `"xbox"` |
| `virtual_x_vid` / `virtual_x_pid` | `5650` / `0001` | Identity of the virtual Xbox 360, in hexadecimal |
| `virtual_direct_vid` / `virtual_direct_pid` | `054C` / `05C4` | Identity of the virtual DualShock 4 |
| `locale` | `"en"` | Interface language: `"en"` or `"es"` (see [Localization](#localization)) |
| `font_size` | `17` | Interface font size, in pixels |
| `console` | `false` | Opens a console window with the live log |
| `log_level` | `"info"` | `trace`, `debug`, `info`, `warn` or `error`. `trace` dumps the raw reports: only for diagnostics |

Inside `"pad_configurations"`, Mapper settings:

| Key | If missing | What it does |
|---|---|---|
| `stick_select_threshold` | `0.85` | How far you have to tilt a stick (0 to 1) to select that direction |
| `stick_hold_ms` | `2000` | How long you have to hold it, in milliseconds |
| `gyro_select_threshold` | `0.24` | The same for selecting a turn |
| `accel_select_threshold` | `0.5` | The same for selecting a tilt |
| `mouse_speed_min` / `mouse_speed_max` | `100` / `18000` | Range of the mouse speed slider, in px/s |
| `accepted_xbox_buttons` | — | Buttons offered as a target. No need to touch it |

**Identity of the virtual controller.** PadsWay recognizes its own virtual controller by its VID/PID, so
that it doesn't read itself. The Xbox 360's is made up on purpose, so that it doesn't match any real
controller's. The DualShock 4's has to be that of a genuine one, and that brings a
[limitation](#with-the-dualshock-4-output-padsway-ignores-controllers-with-the-same-vidpid).

### Localization

The texts come from `data/strings/strings_{locale}.json`. If a key is missing, its name is shown instead. To
add a language, copy `strings_en.json` as `strings_xx.json`, translate the values (never the keys) and set
`"locale": "xx"`.

---

## DualShock 4 output — motion replica

The virtual DS4 receives the **uncalibrated** readings of the physical controller's gyroscope and
accelerometer, multiplied by one factor per sensor that converts its units to those of a DualShock 4. The
factors are set by hand in the controller's `"imu"` block, in `data/controllers.json`:

```json
"imu": {
  "gyro_replica_scale":  1.0,
  "accel_replica_scale": 2.0
}
```

- `1` (the value if the key is missing): same units as a DS4.
- `0`: don't replicate that sensor. The virtual DS4 looks like a controller without it.
- **The wizard doesn't write them**: a newly paired controller is left at 1, and pairing it again deletes
  them. Calibration neither uses nor touches them.
- **Working out the accelerometer's**: its calibrated maximum comes from gravity, which is the same for all
  of them. On a Sony it is 0.25, so factor = 0.25 / your controller's maximum. The gyroscope's maximum comes
  from a gesture made by hand: it is only a rough guide.

| Controller | `gyro_replica_scale` | `accel_replica_scale` | Notes |
|---|---|---|---|
| DualShock 4, DualSense | 1 | 1 | Exact replica |
| 8BitDo Pro 3 (D-mode) | 1 | 2 | Its accelerometer calibrates to 0.12–0.13, half of a Sony's |
| 8BitDo Pro 2 (D-mode) | 0 | 0 | It doesn't send motion reliably: better not to replicate it |

Other details:
- The battery is sent as full and plugged in; not every program shows it.
- The full report needs ViGEmBus 1.17 or later. With an older one, the virtual DS4 works without motion or
  touchpad.

---

## Adding a new controller — `data/controllers.json`

Each item in `"controllers"` describes **one physical controller in one mode**: the same controller in
D-mode and in X-mode is two entries. Normally the [wizard](MANUAL.md#controller-pairing-wizard) creates it
and the Mapper and Calibration fill it in; editing it by hand is for fine adjustments.

Full example, an 8BitDo Pro 2 in D-mode:

```json
{
  "controllers": [
    {
      "config_id": "8bitdo-pro-2-d-mode",
      "source_name": "8BitDo Pro 2 (D-mode)",
      "mode": "d",
      "layout_id": "8BitDo-Pro2",
      "product_name": "8BitDo Pro 2",
      "ids": [ { "vid": "2DC8", "pid": "6006" } ],
      "buttons": {
        "1":  { "physical": "a", "virtual": "a" },
        "2":  { "physical": "b", "virtual": "b" },
        "3":  { "physical": "rp" },
        "4":  { "physical": "x", "virtual": "x" },
        "5":  { "physical": "y", "virtual": "y" },
        "6":  { "physical": "lp" },
        "7":  { "physical": "l1", "virtual": "l1" },
        "8":  { "physical": "r1", "virtual": "r1" },
        "11": { "physical": "select", "virtual": "select" },
        "12": { "physical": "start", "virtual": "start" },
        "13": { "physical": "home", "virtual": "home" },
        "14": { "physical": "l3", "virtual": "l3" },
        "15": { "physical": "r3", "virtual": "r3" }
      },
      "axes": {
        "hid_x":     { "target": "left_x",    "invert": false },
        "hid_y":     { "target": "left_y",    "invert": true  },
        "hid_z":     { "target": "right_x",   "invert": false },
        "hid_rz":    { "target": "right_y",   "invert": true  },
        "hid_accel": { "target": "trigger_l", "invert": false },
        "hid_brake": { "target": "trigger_r", "invert": false }
      },
      "dpad": "hid_hat"
    }
  ]
}
```

| Field | Meaning |
|---|---|
| `config_id` | **Required** and unique. Identifies the entry within PadsWay. The wizard creates it from the name and it never changes, even if you rename the controller |
| `source_name` | **Required**. The name shown in the interface |
| `ids` | **Required**, with at least one. The VID/PIDs (hexadecimal) this controller appears with in this mode, one per connection. You can see them on the Scanner tab |
| `buttons`, `axes` | **Required**, even if empty (`{}`) |
| `mode` | `"d"` (generic HID, also PlayStation), `"x"` (Xbox) or `"s"` (Switch, future) |
| `layout_id` | The `id` of the [layout](#layouts--datapad_layoutsjson) that is drawn |
| `product_name` | If present, the controller's HID name has to contain it (case-insensitive). Essential when several controllers share a VID/PID: `045E:02E0` is both the Pro 2 and the Zero 2 in X-mode. An `id` can have its own |
| `dpad` | `"hid_hat"` if the D-pad is a *hat switch*, the usual case. Otherwise, leave it out |
| `protocol` | Forces a decoder: `"generic_hid"`, `"dualshock4"` or `"dualsense"`. Without it, it is chosen by VID/PID |

> **An error in a single entry leaves PadsWay without controllers**: if something required is missing, a
> `config_id` is repeated or the JSON is malformed, the engine doesn't start and the Engine tab shows
> `Config error: ...` with the reason.

**What the wizard does with an entry:**
- **Pairing again** a controller that is already configured replaces it entirely. Only `config_id`, `ids`
  and `product_name` survive: what was saved in the Mapper and in Calibration is lost.
- **Use that mapping** (another connection of the same controller) only adds the new VID/PID to the `ids` of
  the chosen entry. The ones offered are those with the same `layout_id` and `mode`.
- **Split this controller** takes its VID/PID out of the shared entry and creates another.
- `imu` and `touchpad` are only written if their step ended well.

### Axes

The keys of `"axes"` are the axes the controller sends:

| Key | Usage | On the Scanner tab | Typical use |
|---|---|---|---|
| `hid_x` | `0x30` | X | Left stick X |
| `hid_y` | `0x31` | Y | Left stick Y |
| `hid_z` | `0x32` | Z | Right stick X, or both triggers together in X-mode |
| `hid_rx` | `0x33` | Rx | Right stick X in X-mode; L2 on Sony controllers |
| `hid_ry` | `0x34` | Ry | Right stick Y in X-mode; R2 on Sony controllers |
| `hid_rz` | `0x35` | Rz | Right stick Y |
| `hid_brake` | `0xC4` | Brake | One trigger |
| `hid_accel` | `0xC5` | Accel | The other trigger |

The first six belong to the *Generic Desktop* page (`0x01`). The last two are the brake and the accelerator
of steering wheels (*Simulation Controls*, `0x02`), which many controllers reuse for the triggers. Don't
trust the name: on 8BitDo controllers, `hid_accel` is L2 and `hid_brake` is R2.

`target` is what each axis corresponds to:

| `target` | Range | Description |
|---|---|---|
| `left_x`, `left_y`, `right_x`, `right_y` | -1 to +1 | Sticks. Positive = **right** and **up** |
| `trigger_l`, `trigger_r` | 0 to 1 | **L2** and **R2**, each on its own axis |
| `trigger_combined` | -1 to +1 | Both on one axis: positive = L2, negative = R2. Pressed at the same time, they cancel out |

`"invert": true` changes the sign. In HID the Y axis usually grows **downwards**, so Y axes almost always
need it. The **Invert** checkbox in Calibration writes this same field.

### Buttons

The keys of `"buttons"` are the numbers the Scanner shows, from 1 to 32. Each button separates two things:

- **`physical`** — which button it is on the real controller. It is what lights up on the drawing of the
  physical controller, and it doesn't change even if a profile gives it another action. Values: those in the
  table below, plus `l4`, `r4`, `lp`, `rp` (paddles) and `mute`.
- **`virtual`**, or an [action](#actions) — what it does when pressed. With neither, it only lights up.

| `virtual` | Virtual controller |
|---|---|
| `a`, `b`, `x`, `y` | A, B, X, Y (Cross, Circle, Square, Triangle) |
| `l1`, `r1` | LB, RB |
| `l2`, `r2` | Triggers, fully pressed |
| `l3`, `r3` | Stick clicks |
| `select`, `start` | Back, Start (Share, Options) |
| `home` | Guide (PS) |
| `touch_btn` | Touchpad click, **only with the DualShock 4 output** |
| `dpad_up`, `dpad_down`, `dpad_left`, `dpad_right` | D-pad |
| `left_x_pos`, `left_x_neg`, `left_y_pos`... `right_y_neg` | One direction of a stick, all the way |

The short form `"1": "b"` is equivalent to `"1": { "physical": "b", "virtual": "b" }`.

### Actions

What you can put instead of `virtual`:

```json
{ "physical": "home", "type": "keyboard",    "keys": ["alt", "tab"] }
{ "physical": "l3",   "type": "mouse_click", "button": "left" }
{ "physical": "rp",   "type": "macro",       "name": "MyMacro" }
{ "physical": "lp",   "type": "bot",         "name": "LightningBot" }
{ "physical": "l2",   "type": "trigger",     "target": "l2" }
```

- **`keyboard`** presses the keys in order and releases them when you release the button. Names: `alt`,
  `ctrl`, `shift`, `win`, `tab`, `enter`, `esc`, `space`, `backspace`, `delete`, `insert`, `home_key`,
  `end`, `pageup`, `pagedown`, `up`, `down`, `left`, `right`, `f1` to `f12`, letters and numbers. `home_key`
  is the Home key on the keyboard; plain `home` is the controller's button. An unknown name is ignored.
- **`mouse_click`**: `left`, `right` or `middle`.
- **`macro`**: see the next section.
- **`bot`** turns the bot on or off with each press.
- **`trigger`** takes the trigger (`l2` or `r2`) all the way. It is for controllers with digital triggers.

#### `macro` action — from the library or written in the button

The library, `data/macros.json`, is an object with the name of each macro and its text:

```json
{
  "MyMacro": "A, B, X",
  "Turbo A": "A*DO"
}
```

A button can point to a macro in the library or have it written in place:

```json
"15": { "physical": "r3", "type": "macro", "name": "MyMacro" }
"15": { "physical": "r3", "type": "macro", "name": "", "execution": "A, B, X" }
```

If there is an `execution`, that one is used and the library isn't checked; it is what **Edit inline...**
saves. `name` must always be there, even if empty: without it, the file doesn't load. If the name doesn't
exist in the library, the button does nothing. The macro syntax → [MACROS.md](MACROS.md).

### Actions on the D-pad, triggers and half-axes

Buttons aren't the only ones that have actions. All these blocks are optional; whatever isn't in them works
as on a normal controller:

| Block | Keys | Source |
|---|---|---|
| `dpad_remap` | `up`, `down`, `left`, `right` | D-pad |
| `trigger_actions` | `l2`, `r2` | Triggers |
| `axis_actions` | `left_x_pos`, `left_x_neg`... `right_y_neg` | Each direction of the sticks |
| `gyro_actions` | `x_pos`, `x_neg`... `z_neg` | Gyroscope: X = pitch, Y = turning sideways, Z = roll |
| `accel_actions` | `x_pos`, `x_neg`... `z_neg` | Accelerometer: X = sideways tilt, Y = forward/backward tilt |
| `touch_zone_actions` | The zone's `id` | Touchpad, Zones mode |
| `touch_gesture_actions` | The gesture | Touchpad, Gesture mode |

The gestures are `up`, `up_right`, `right`, `down_right`, `down`, `down_left`, `left`, `up_left` (one
finger) and `parallel_up`, `parallel_down`, `twist_up_down`, `twist_down_up`, `pinch_close`, `pinch_open`
(two fingers).

```json
"dpad_remap": {
  "up":   "left_y_pos",
  "down": { "type": "keyboard", "keys": ["s"] }
},
"trigger_actions": {
  "l2": { "virtual": "l1" },
  "r2": { "ranges": [
    { "from": 0.1,  "to": 0.55, "action": { "virtual": "a" } },
    { "from": 0.55, "to": 1.0,  "action": { "type": "macro", "name": "MyMacro" } }
  ] }
},
"axis_actions": {
  "left_x_pos": { "virtual": "dpad_right" },
  "left_x_neg": { "virtual": "dpad_left" }
}
```

- **`ranges`** divides the travel (0 to 1) among several actions. It works on the triggers and on any
  half-axis. A section without an `action` does nothing. Macros, [only from the
  library](#in-ranges-macros-must-come-from-the-library).
- An analog source with a digital target (button, key, macro...) presses it from 10% of the travel. On
  half-axes you change it with `"threshold": 0.3`.
- `axis_actions` is also the way to configure a **D-pad that arrives as axes** instead of a *hat switch*,
  such as the 8BitDo Zero 2's: `hid_x` → `left_x`, `hid_y` → `left_y`, and the four directions to `dpad_*`.

### Calibration, IMU and touchpad

```json
"stick_calibration":   { "left": { "deadzone": 0.04, "max": 1.0 }, "right": { "deadzone": 0.04, "max": 1.0 } },
"trigger_calibration": { "l2":   { "deadzone": 0.0,  "max": 1.0 }, "r2":    { "deadzone": 0.0,  "max": 1.0 } }
```

`deadzone` and `max` are the inner and outer settings of the [Calibration
panel](MANUAL.md#calibration-panel), as a fraction of the travel.

**`imu`** — where the gyroscope and the accelerometer are within the report. The wizard writes it:

| Field | Meaning |
|---|---|
| `enabled` | `true` to use the sensors |
| `gyro_x_offset`, `gyro_y_offset`, `gyro_z_offset` | Byte where each axis starts, counting from 0 (0 is the report's identifier). Each axis is 16 bits, signed, *little-endian* |
| `gyro_scale` | Converts the reading to -1..+1: `1/32768` |
| `gyro_x_invert`... | Changes the sign of the axis |
| `gyro_x_deadzone`, `gyro_x_max`... | Calibration. `max` can go above 1 (less sensitive) |
| `accel_...` | The same for the accelerometer |
| `gyro_replica_scale`, `accel_replica_scale` | See [motion replica](#dualshock-4-output--motion-replica) |

The `touchpad` block is in [Touchpad](#touchpad--setting-up-a-new-controller-with-touch).

---

## How to find the mapping of a new controller

The wizard does all of this by itself. To do it by hand, or to understand why something doesn't add up:

1. Connect the controller and choose it on the **Scanner** tab. Its name and its VID/PID are there.
2. Press each button and write down the number that lights up.
3. Move each stick and see which bar changes. If up or right goes to **negative**, that axis needs
   `"invert": true`.
4. Squeeze the triggers:
   - each one moves its own bar, from -1 to +1 → `trigger_l` and `trigger_r`;
   - both move the same one, which is in the middle at rest → `trigger_combined`;
   - no bar moves, only buttons light up → digital triggers, `trigger` action.
5. Press the D-pad. If the **Hat** compass moves, `"dpad": "hid_hat"`. If axes move, `axis_actions`.
6. Close PadsWay, add the entry to `controllers.json` and open it again.

Some controllers send L2 and R2 twice, as an axis and as a button. Use the axis and leave the buttons out.

For the gyroscope and the touchpad, **Raw bytes** shows the full report, with the index of each byte above
it. Finding the sensors by eye is hard work: better to use the wizard.

---

## Mouse movement — JSON format

It is set per half-axis, in `axis_actions` (sticks), `gyro_actions` or `accel_actions`. The editor always
writes both halves of the axis:

```json
"axis_actions": {
  "right_x_pos": { "target": "mouse_x", "speed": 6000 },
  "right_x_neg": { "target": "mouse_x", "speed": 6000 },
  "right_y_pos": { "target": "mouse_y", "speed": 6000 },
  "right_y_neg": { "target": "mouse_y", "speed": 6000 }
}
```

- `speed`: the cursor's speed in **pixels per second with the axis all the way** (6000 if missing). It is
  based on time, so it feels the same on a controller that sends 100 reports per second and on one that
  sends 1000.
- `"invert": true` reverses the direction, only for that half. The editor offers it with the gyroscope; on a
  stick you add it by hand.
- The editor's slider goes from 100 to 18000 px/s. On a very high resolution monitor it may fall short:
  change it with `mouse_speed_min` and `mouse_speed_max` in
  [`virtualpad.json`](#configuration--datavirtualpadjson).

---

## Game profiles — JSON format

A profile is a layer on top of the active controller's entry. It doesn't say which controller it is for: the
same file works for all of them.

```json
{
  "profile_name": "Final Fantasy X",
  "buttons": {
    "r3":   { "type": "macro",       "name": "LuluOverdrive" },
    "home": { "type": "keyboard",    "keys": ["alt", "tab"]  },
    "l3":   { "type": "mouse_click", "button": "left"        },
    "lp":   { "virtual": "a" }
  },
  "context_bots": ["LightningBot"]
}
```

**Keys of `"buttons"`.** They are the **virtual** name the button produces in the Mapper: `"a"` is the
button that acts as A there, whichever it is on each controller. Those that don't produce any (`lp`, `rp`,
`l4`, `r4`, `mute`, `touch_btn`) go by their physical name. If you need to point to a specific physical
button, put `phys:` in front, as in `"phys:a"`; the editor adds it only when the name would be ambiguous.

**The other blocks** have the same names as in `controllers.json`, but they don't all combine with the base
in the same way:

| Block | What happens to what you don't declare |
|---|---|
| `buttons` | Inherited, button by button |
| `trigger_actions` | Inherited, trigger by trigger. `"l2": null` gives that trigger its normal function back |
| `touchpad` | Inherited, field by field. It only accepts `surface_mode`, `analog_target`, `zone_template_id` and `zones` |
| `axis_actions`, `gyro_actions`, `accel_actions`, `dpad_remap`, `touch_zone_actions`, `touch_gesture_actions` | **Not inherited**: if the block is there, it replaces the Mapper's entirely, and whatever is missing goes back to its normal function |

- `context_bots`: bots that turn on while the profile is active.
- What the active controller doesn't have is ignored, without an error.
- The editor only saves what differs from the Mapper.
- Macros with a `name` are saved by name: to share a profile, share its macros too.

**Creating one by hand**: save the JSON in `data/profiles/` with any file name and restart PadsWay. The list
shows the `profile_name`; a file without one, or malformed, doesn't appear.

---

## Layouts — `data/pad_layouts.json`

A layout defines what a controller looks like in PadsWay: which elements it has, where each one goes, with
which image, and which controller input moves it or lights it up. The images aren't here, but in `images/`.
It is what you edit on the [Layout](MANUAL.md#layout-editor) tab:

```json
{
  "layouts": [
    {
      "id": "8BitDo-Zero2",
      "canvas": { "W": 480, "FrontH": 200, "TopH": 320 },
      "components": [
        { "id": "btnA", "type": "button", "view": "top", "state": "btnA",
          "image": "buttons/CircularButton.png", "cx": 350, "cy": 300, "w": 40, "h": 40 }
      ]
    }
  ]
}
```

- **`id`** is what goes in the controller's `layout_id`. If you change one, change the other.
- **`components`** are drawn in order: the last one ends up on top.
- **`cx`, `cy`** are the **center** of the element, in canvas pixels.
- **`image`** is a path relative to `images/`. Folders and sizes → manual, [your own
  images](MANUAL.md#before-you-start--your-own-images).
- **`state`** (or `state_x`, `state_up`...) says which controller input lights it up or moves it: `btnA`,
  `leftX`, `dpadUp`, `triggerL`...

**Backup copy.** The first time you save, the previous file is copied to `pad_layouts.json.bak`. If there is
already a `.bak` it isn't overwritten: to get a new copy, delete the old one. If `pad_layouts.json` can't be
read at startup, PadsWay uses the `.bak` and warns you.

### State map (`data/state_map.json`)

Links the layout's `state` values to what the wizard has to ask for and write:

```json
{
  "state_map": {
    "btnA":     { "physical": "a",  "type": "button" },
    "btnLP":    { "physical": "lp", "type": "physical_only" },
    "triggerL": { "physical": "l2", "type": "trigger", "axis_target": "trigger_l",
                  "prompt_key": "wizard.press_trigger_l", "invert_if_positive": false },
    "leftY":    { "type": "axis", "axis_target": "left_y",
                  "prompt_key": "wizard.push_left_y", "invert_if_positive": true },
    "dpadUp":   { "type": "dpad", "direction": "up" }
  }
}
```

- `button` writes `physical` and `virtual`; `physical_only`, only `physical` (paddles, Mute, touchpad
  click).
- `prompt_key`: key of the text that asks for the movement. The text is in `data/strings/strings_*.json`,
  one per language (`wizard.push_left_y` is "Push the left stick DOWN").
- `invert_if_positive`: if the axis goes positive when you do what that text asks for, it is saved as
  inverted.
- An element whose `state` isn't here doesn't generate any step in the wizard.

---

## Touchpad — setting up a new controller with touch

For the wizard to look for the touchpad, the controller's layout has to include a touchpad element. The
wizard locates the data within the report and measures the surface; the Mapper and Calibration add the rest:

```json
"touchpad": {
  "enabled": true,
  "data_offset": 35,
  "max_x": 1919,
  "max_y": 942,
  "surface_mode": "zones",
  "analog_target": "left",
  "zone_template_id": "split-lr-2",
  "zones": [ ],
  "x_max": 1.0,
  "y_max": 1.0
}
```

| Field | Meaning |
|---|---|
| `data_offset` | Byte where the first finger's data starts |
| `max_x`, `max_y` | Maximum coordinates of the surface |
| `surface_mode` | `unassigned`, `mouse`, `analog`, `gesture` or `zones` |
| `analog_target` | Analog mode: `left`, `right` or `both` |
| `zone_template_id`, `zones` | Zones mode: the chosen template and its copy adjusted for this controller |
| `x_max`, `y_max` | Edge calibration |

> **Only Sony's format is understood**: 4 bytes per finger and two fingers in a row. In the first byte, bit
> 7 set to 0 means "touching"; the other three hold X and Y, 12 bits each. A touchpad that sends anything
> else can't be configured, neither with the wizard nor by hand.

**Zone templates** (`data/touch_zone_templates.json`). Each one is an `id` and a list of `regions` with
coordinates from 0 to 1, with the origin at the top left. Shapes:
- `rect`: `x_min`, `x_max`, `y_min`, `y_max`.
- `wedge`, a slice from the center: `angle_from`, `angle_to`, in degrees. 0 = right, 90 = down.
- `circle`, a disc in the center: `radius`.

If two zones overlap, the first in the list wins; that is why the center circles come first. The templates
you add appear in the Mapper with their `id` as their name.

---

## Button map by controller

The controllers that come in the factory `controllers.json`. "Physical" is the letter printed on the
controller and, unless stated otherwise, each button produces its own name. Those marked with **—** have no
equivalent on an Xbox controller: they do nothing until you assign them something.

> **The letters on 8BitDo controllers.** The Pro 2 and the Zero 2 have Nintendo-style letters (bottom = B)
> and PadsWay respects them: the button printed B acts as B, even though on an Xbox controller A is in that
> place. The Pro 3 is mapped like an Xbox one (bottom = A). If you prefer it the other way, change it in the
> Mapper.

### 8BitDo Pro 3 and Pro 2 — D-mode

Pro 3: `2DC8:6009`. Pro 2: `2DC8:6006`. Same VID/PID over USB and over Bluetooth.

| HID button | Pro 3 | Pro 2 |
|---|---|---|
| 1 | B | A |
| 2 | A | B |
| 3 | Rp **—** | Rp **—** |
| 4 | Y | X |
| 5 | X | Y |
| 6 | Lp **—** | Lp **—** |
| 7 / 8 | L1 / R1 | L1 / R1 |
| 11 / 12 | Select / Start | Select / Start |
| 13 | Home | Home |
| 14 / 15 | L3 / R3 | L3 / R3 |
| 17 / 18 | L4 **—** / R4 **—** | doesn't have them |

- Sticks: `hid_x`, `hid_y`, `hid_z`, `hid_rz`. Triggers: L2 = `hid_accel`, R2 = `hid_brake`, independent.
- The triggers also send a digital button, which PadsWay doesn't use.
- Gyroscope and accelerometer only in this mode. On the Pro 2 they don't arrive reliably.

### Controllers in X-mode

They all use Xbox numbering:

| HID button | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| Pro 3 (`2DC8:310B`), F310 (`046D:C21D`) | A | B | X | Y | L1 | R1 | Select | Start | L3 | R3 |
| Pro 2 (`045E:028E` USB, `045E:02E0` BT) | B | A | Y | X | L1 | R1 | Select | Start | L3 | R3 |
| Zero 2 (`045E:02E0` BT) | B | A | Y | X | L1 | R1 | Select | Start | none | none |

- Sticks: `hid_x`, `hid_y`, `hid_rx`, `hid_ry`.
- **L2 and R2 share an axis** (`hid_z` → `trigger_combined`): squeezed at the same time, they cancel out.
  The Zero 2 has no triggers.
- The paddles and L4/R4 don't arrive in this mode.
- **The Pro 2's Home over Bluetooth**: it is button 11 and comes unassigned on purpose. It arrives as a 15
  to 47 ms pulse even if you hold it down, and some presses are lost; the same happens without PadsWay.
- `045E:028E` is also the VID/PID of the wired Xbox 360 controller. The Pro 2's entry has a `product_name`
  so that they aren't confused.

### Logitech F310 — D-mode

`046D:C216`

| HID button | Physical |
|---|---|
| 1 / 2 / 3 / 4 | X / A / B / Y |
| 5 / 6 | LB / RB |
| 7 / 8 | LT / RT |
| 9 / 10 | Back / Start |
| 11 / 12 | L3 / R3 |

- Sticks: `hid_x`, `hid_y`, `hid_z`, `hid_rz`.
- **The triggers are buttons, without travel.** The controller itself reports them as pressed about halfway,
  and PadsWay can't make it happen earlier: before that point nothing arrives. If you need the travel, use
  X-mode.
- They are listed as `lp` and `rp`, with the `trigger` action to L2 and R2. If you run the wizard again they
  are left without an action: assign them in the Mapper.
- It has no Home.

### DualShock 4 v2 and DualSense

DualShock 4 v2: `054C:09CC`. DualSense: `054C:0CE6`. Same VID/PID over USB and over Bluetooth, and
everything works over both connections.

| HID button | Physical | Virtual |
|---|---|---|
| 1 / 2 / 3 / 4 | Square / Cross / Circle / Triangle | X / A / B / Y |
| 5 / 6 | L1 / R1 | LB / RB |
| 9 | Share (DS4), Create (DualSense) | Back |
| 10 | Options | Start |
| 11 / 12 | L3 / R3 | L3 / R3 |
| 13 | PS | Guide |
| 14 | Touchpad click | **—** With the DualShock 4 output, the virtual controller's click |
| 15 | Mute (DualSense only) | **—** |

- Sticks: `hid_x`, `hid_y`, `hid_z`, `hid_rz`. Triggers: L2 = `hid_rx`, R2 = `hid_ry`, independent.
- Touchpad: DS4 `data_offset` 35, 1919 × 942; DualSense `data_offset` 33, 1919 × 1079.
- If the DualSense doesn't connect over Bluetooth, see [Known
  limitations](#the-dualsense-doesnt-show-up-over-bluetooth-and-switches-off-after-a-few-seconds).

### 8BitDo Zero 2 — D-mode

`2DC8:3230` over Bluetooth, `2DC8:9018` over USB. Both in the same entry.

| HID button | Physical |
|---|---|
| 1 / 2 / 4 / 5 | A / B / X / Y |
| 7 / 8 | L1 / R1 |
| 11 / 12 | Select / Start |

- The D-pad arrives as the axes `hid_x` and `hid_y`, not as a *hat switch*, in X-mode too.
- **Over a cable it is always D-mode**: even if it is in X-mode over Bluetooth, when you plug it in it
  appears as `2DC8:9018`.
- In its macOS mode it presents itself as a DualShock 4 v1 (`054C:05C4`), and that [clashes with the
  DualShock 4 output](#with-the-dualshock-4-output-padsway-ignores-controllers-with-the-same-vidpid).

---

## Known limitations

The ones specific to a particular controller are in the [button map](#button-map-by-controller).

### There is no vibration

PadsWay works in one direction only, from the controller to the game. What the game sends back stays in the
virtual controller: vibration, with both outputs, and the DualShock 4's light bar. The DualSense's adaptive
triggers don't work either, because the game doesn't see a DualSense. For now there is no way to enable it.

### With the DualShock 4 output, PadsWay ignores controllers with the same VID/PID

The virtual DualShock 4 presents itself as a genuine DS4 **v1** (`054C:05C4`), and PadsWay can't tell it
apart from a physical one: it discards both. It affects the DS4 v1 and the 8BitDo Zero 2 in macOS mode,
which uses the same VID/PID. It doesn't happen with the Xbox output.

| Your controllers | What to do |
|---|---|
| DS4 v1, or Zero 2 in macOS mode | Use the Xbox output, or set `"virtual_direct_pid": "09CC"` in [`virtualpad.json`](#configuration--datavirtualpadjson): the virtual one then presents itself as a DS4 v2. With the Zero 2 you can also use another of its modes |
| DS4 v2 (`054C:09CC`) | Nothing: it works with the factory values |
| A v1 and a v2 | Use the Xbox output and choose whichever you want. With the DualShock 4 output, one of the two is always ignored. In the future, when PadsWay supports several controllers at once, using both together will only be possible with the Xbox output |

### A game that only uses XInput sees four controllers at most

It is a limit of XInput. Virtual Xbox 360 controllers and physical controllers in X-mode count. With the
DualShock 4 output, the virtual controller doesn't take up any of those four slots, but the game has to
support DualShock 4 or DirectInput controllers.

### In X-mode there is no gyroscope, no paddles and no independent triggers

The controller is limited to what an Xbox 360 one has, and PadsWay reads both triggers on a single axis:
squeezed at the same time, they cancel out. If the controller has D-mode, use it.

### Only touchpads with Sony's format are supported

For now, only the DualShock 4, the DualSense and those that send their data the same way. See
[Touchpad](#touchpad--setting-up-a-new-controller-with-touch).

### The wizard may save a stick the wrong way round

It happens if you are already pushing the stick when its step starts: PadsWay takes that position as rest.
Release it between one step and the next. If it has already happened, check **Invert** on that axis, in the
[Calibration panel](MANUAL.md#calibration-panel).

### In ranges, macros must come from the library

When you divide the travel of a trigger, a stick or a turn into [ranges](MANUAL.md#ranges), each section can
launch a saved macro, but not one written on the spot with **Edit inline...**. Save it to the library first
and choose it by name. In the JSON, an `execution` inside a section is ignored.

### The DualSense doesn't show up over Bluetooth and switches off after a few seconds

The pairing is broken in Windows; it has nothing to do with PadsWay. Remove it in Settings → Bluetooth and
pair it again (Create + PS until it flashes twice in a row), with the battery charged.

### User names in an alphabet different from Windows'

The problem is the mix: a user name in Cyrillic or Chinese on a Spanish Windows, for example. In that case,
the installed version may not find your data folder. On a Russian or Chinese Windows, those same names work;
and on a Spanish one, so do accented letters and ñ.

What counts is the **language for non-Unicode programs** (the system locale), which usually matches Windows'
language. A few alphabets, such as Hindi or Georgian, don't have that option and may always fail. The
solution is the portable version, in a folder without those characters.

---

## For developers

### Building

- **Visual Studio 2026** with the C++ tools (toolset v145, C++20) and the Windows SDK.
- **[ViGEmClient](https://github.com/nefarius/ViGEmClient) is not in the repository.** Clone it into a `Git`
  folder next to PadsWay's, and build its `Release_LIB | x64` configuration with the same Visual Studio:

  ```
  <your folder>\
  ├── PadsWay\            this repository
  └── Git\
      └── ViGEmClient\
  ```

  If you prefer it somewhere else, change `$(SolutionDir)..\Git\ViGEmClient` in *Additional Include
  Directories* and *Additional Library Directories* of `PadsWay` and `PadsWayE2E`.
- ImGui, nlohmann/json, spdlog and Catch2 are included.
- **Build `Release | x64`.** `ViGEmClient.lib` is Release only, so Debug doesn't link. To debug, press F5 in
  Release: it generates a PDB.

The result is `x64\Release\PadsWay.exe`. The solution also has:

| Project | What it is |
|---|---|
| `PadsWayTests` | Unit tests (Catch2) |
| `PadsWayE2E` | End-to-end tests of the assignments, with a simulated DS4 → [`PadsWayE2E/cases/README.md`](../PadsWayE2E/cases/README.md) |
| `LightningBotDLL`, `TestBotDLL` | The example bot and the one the tests use |

### Running from source

When you launch with F5 from Visual Studio, the working directory is the project folder (`PadsWay\`): the
factory data comes from there, but your configuration goes to `%LOCALAPPDATA%\PadsWay`. To keep everything
in `PadsWay\data\`, create an empty `portable.txt` in `PadsWay\`. It is in `.gitignore`.

### Writing a bot

A bot is a 64-bit DLL with the functions in `PadsWay/bots/bot_api.h`. `LightningBotDLL` works as a template.
Six are required, with C linkage (`extern "C"`) and `__cdecl`; if one is missing, the bot is discarded with
a warning in the log:

| Function | When it is called |
|---|---|
| `bot_name` | On loading. The name shown in the interface and saved in the JSON files |
| `bot_create` / `bot_destroy` | On loading and unloading. `bot_create` returns the *handle* the others receive |
| `bot_start` / `bot_stop` | When it is turned on and off |
| `bot_tick` | On every pass of the engine while it is on. It fills in a `BotOutput` (buttons, triggers, sticks) and returns non-zero if it has to be applied |

`bot_tick` runs on the thread that reads the controller: if it is slow, the controller lags. Heavy work,
such as looking at the screen, goes on its own thread. A bot is code that runs inside PadsWay, with its same
permissions: only install bots from people you trust.

### Making a release (installer + portable zip)

1. Build `Release | x64` in Visual Studio.
2. From the root of the repository, with the right version:
   ```powershell
   powershell -ExecutionPolicy Bypass -File installer\package.ps1 -Version 1.0
   ```

It leaves in `dist\`:
- `PadsWay-v<ver>-win64\` — the folder with the contents,
- `PadsWay-v<ver>-win64.zip` — the portable version,
- `PadsWay-v<ver>-setup.exe` — the installer.

`-SkipZip` and `-SkipInstaller` generate only one part. The installer needs [**Inno Setup
7**](https://jrsoftware.org/isdl.php); if the script doesn't find it, pass `-Iscc <path to ISCC.exe>`.

**What goes in** is decided by the script alone: the executable, the factory data (with the controllers in
the repository's `controllers.json`), the images and the documentation. Profiles, macros and bots never go
in. `virtualpad.json` goes out with the console disabled, in English and with the Xbox output; everything
else, as it is in the repository.

**Drivers.** The installer carries ViGEmBus and HidHide inside and installs them silently if they are
missing; the zip doesn't include them. The script downloads them once to `installer\redist\` and checks
their SHA-256 on every run. To update the version of one, change its name, URL and hash in `package.ps1`
**and** the file name in `PadsWay.iss`.

**`portable.txt`** is added directly to the zip, not to the folder, because the folder is also what the
installer packs.
