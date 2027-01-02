# PadsWay — Installation Guide (Quick Start)

A short guide to get PadsWay running from scratch: install it (with the installer, which sets up
the drivers for you, or with the portable zip plus the drivers by hand) and pair your controller. For
the technical details (`controllers.json` format, manual editing, per-controller button maps, etc.) see
the [technical reference](docs/TECHNICAL.md).

[Leer en español](QUICK_START.es.md)

---

## In 4 steps

1. Run the installer `PadsWay-vX.Y-setup.exe` — it also installs the **ViGEmBus** and
   **HidHide** drivers if they're missing. *(Portable zip instead: install both drivers by hand
   and unzip PadsWay into a folder you can write to — see section 3.)*
2. Reboot if the installer asks you to.
3. Run `PadsWay.exe` and pair your controller with the wizard.
4. Open your game: a virtual Xbox 360 controller appears (you can switch it to a DualShock 4).

---

## 1. Requirements

| Requirement | Detail |
|---|---|
| OS | Windows 10 64-bit (or later) |
| GPU | Any — the app uses DirectX 11 with fallback to DX10 and software rendering (WARP) |
| Hardware | Modest. Runs on low-end machines (tested on a 1.44 GHz Intel Atom with 4 GB RAM) |
| Screen | 1280×800 or larger — the window needs room, above all in width |
| ViGEmBus | **Required** — creates the virtual controller (Xbox 360 or DualShock 4) |
| HidHide | **Recommended** — hides the physical controller from games to avoid double input |

> ViGEmBus and HidHide are by the same author (Nefarius). The installer sets them up for you;
> with the portable zip you install them by hand, like any Windows driver. Either way, PadsWay
> controls them automatically — no need to open their interfaces by hand.

---

## 2. Install PadsWay

There are two ways to get PadsWay. Pick one:

| | Installer (`PadsWay-vX.Y-setup.exe`) | Portable (`PadsWay-vX.Y-win64.zip`) |
|---|---|---|
| Drivers | **Installed for you** if missing | **By hand** (section 3) |
| Admin rights | Yes (to install the drivers) | Only to install the drivers |
| Uninstall | Settings > Apps > Installed apps | Delete the folder |

### Option A — Installer

1. Download `PadsWay-vX.Y-setup.exe` and run it. Windows will ask for administrator rights.
2. Follow the steps. Near the end the setup installs **ViGEmBus** and **HidHide** if they
   aren't on the PC yet — no extra windows, it's all part of the same install. If they're
   already installed, they're left as they are.
3. If the last page offers to restart the PC, do it before playing.

That's it — skip to [section 4](#4-first-launch).

> **Uninstalling** removes PadsWay and asks whether to delete your settings too. The ViGEmBus
> and HidHide drivers are **left installed** (other programs may use them); you can remove
> them from Settings > Apps > Installed apps if you no longer need them.

### Option B — Portable zip

Follow section 3: drivers by hand, then unzip.

---

## 3. Portable zip: drivers and unzip

### 3.1 Install the drivers

Only needed once.

1. **ViGEmBus** — download the installer from the official releases:
   https://github.com/nefarius/ViGEmBus/releases
   Run it and follow the steps (it requires administrator rights).

2. **HidHide** — download the installer from:
   https://github.com/nefarius/HidHide/releases
   Run it the same way. Reboot if the installer asks you to.

> **Versions validated with PadsWay:** `ViGEmBus_1.22.0_x64_x86_arm64` and
> `HidHide_1.5.230_x64`. Install exactly these versions; don't update the drivers on your own
> unless you know what you're doing.

### 3.2 Download and unzip PadsWay

1. Download the `PadsWay-vX.Y-win64.zip` package.
2. Unzip it into a folder **you can write to** — for example `Documents`, the `Desktop`, or
   your own folder such as `C:\PadsWay`.
   - **Do not** leave it inside `C:\Program Files`: Windows (UAC) blocks saving the
     configuration there.
3. PadsWay is **portable**: it installs nothing and touches no registry keys, and it keeps your
   settings inside that same folder. To uninstall, just delete the folder.

The unzipped folder contains:

```
PadsWay.exe
portable.txt  (empty — keeps the settings next to PadsWay.exe)
data/         (strings, layouts, state map)
images/       (controller and macro icons)
```

> **Keep `portable.txt`.** Without it, the zip copy behaves like an installed one and saves its
> settings to `%LOCALAPPDATA%\PadsWay` instead of its own folder.

---

## 4. First launch

1. Run `PadsWay.exe`.
2. The interface starts **in English** by default. To switch to Spanish, close the app and change
   `"locale"` in `data/virtualpad.json` to:

   ```json
   "locale": "es"
   ```

   The file is created on the first launch. It's inside the PadsWay folder with the portable
   zip, and in `%LOCALAPPDATA%\PadsWay\data\` with the installer (paste that path in the Explorer
   address bar). Save and reopen the app.
3. The [controllers PadsWay supports](README.md#supported-controllers) come **already paired**, except
   the GBros. adapter. If yours is one of them, connect it and go straight to
   [section 6](#6-use-it-in-a-game). If not, set it up in the next step.

---

## 5. Set up and test your controller

Four quick steps take you from "plugged in" to "working in games":

**1. Check detection — Scanner tab.** Connect your controller, open the **Scanner** tab and
select your device. Press a few buttons: the scanner should react. This confirms PadsWay reads
your controller over HID.

**2. Get a layout — Layout tab.** Open the **Layout** tab. If a layout for your controller
already exists, use it. If not, create one with **[New]** (it asks for an ID). It does not have
to be an exact replica — you can reuse another controller's images (e.g. the DualShock artwork)
to build, say, an Xbox-style pad.

**3. Pair the controller.** With your layout selected, click **Pair controller** and complete
the wizard's 5 stages:
   1. **Select controller** — pick your device (the ViGEm virtual controller is filtered out).
   2. **Name and mode** — give it a friendly name and check its mode (D-mode, X-mode or
      S-mode). For controllers PadsWay knows, the mode comes already picked.
   3. **Buttons** — press each button as the wizard asks.
   4. **Axes and triggers** — move each stick / press each trigger fully in the arrow's
      direction (left stick X → **right**; Y → **down**; triggers → full press).
   5. **Review** — check and save. This creates/updates `data/controllers.json`.

   > **Pairing again** a controller you already set up replaces its whole configuration (its
   > Mapper settings are lost; game profiles are kept) — the wizard asks first. If it's the same
   > controller on a new connection (Bluetooth instead of USB, say), the wizard offers to reuse
   > its mapping instead.

   > **Controllers with a gyroscope (8BitDo Pro 3 / Pro 2 D-mode, DualShock 4, DualSense):** the wizard
   > adds an extra IMU calibration pass right after the axes — hold the controller still, flip
   > it over once, then repeat a move-to-extreme gesture per axis. See
   > [*Gyroscope / Accelerometer (IMU)*](docs/MANUAL.md#gyroscope--accelerometer-imu) in the manual
   > for mapping it to actions afterward.

   > **Controllers with a touchpad (DualShock 4, DualSense):** the wizard adds a
   > `touch_surface` calibration pass too — lift your finger, tap a short confirmation pattern,
   > then sweep the full X range and the full Y range. See [*Touchpad*](docs/MANUAL.md#touchpad) in
   > the manual for the 5 surface modes (Mouse/Analog/Gesture/Zones/Unassigned) you can pick
   > afterward.

**4. Test it — Pads tab.** Open the **Pads** tab and check the controller responds. If it does,
it's ready to use in your games.

---

## 6. Use it in a game

1. With the controller paired, pick it in the **Engine** tab with **Activate** (if it's the only
   one, PadsWay picks it by itself). PadsWay emits a **virtual Xbox 360 controller** — or a
   **DualShock 4**, chosen in the combo box next to the profile selector; close the game before
   switching.
2. Open your game or Steam: it should detect an "Xbox 360 Controller" (or a DualShock 4).
3. HidHide hides the physical controller so the game doesn't receive double input. **Release**,
   in the Engine tab, gives it back to the rest of the system.

---

## 7. (Optional) Macros and game profiles

- You can create **macros** and **per-game profiles** from the UI itself.
- The full macro syntax is in [MACROS.md](docs/MACROS.md).
- Ready-made per-game profiles and macros are available in the
  [PadsWay-Presets](https://github.com/pooka-v1/PadsWay-Presets) repository.

---

## 8. (Optional) Touchpad

If your controller has one (DualShock 4, DualSense), open the **Mapper** (**Pads** tab), click the
touchpad in the pad image, and pick a surface mode — Mouse, Analog, Gesture, or Zones. Full detail on
the 5 modes, the gesture catalog, and zone templates → [*Touchpad*](docs/MANUAL.md#touchpad) in the
manual.

---

## Troubleshooting

| Symptom | Likely cause / fix |
|---|---|
| The game detects no controller | ViGEmBus isn't installed, or you didn't reboot after installing it |
| The game receives double input | HidHide is missing, or isn't hiding the physical controller |
| The configuration isn't saved | The folder is under `Program Files`; move it to a writable location |
| A DualSense over Bluetooth never shows up and switches itself off after a few seconds | Broken pairing on the Windows side: remove it in Settings → Bluetooth and pair it again, with the battery charged |
| Steam still lists a PlayStation controller you switched off | Windows keeps it "connected" for a while; PadsWay already ignores it. Turn Windows Bluetooth off and on again |
| A game that only reads XInput doesn't see every controller | XInput is capped at 4 Xbox-type controllers (virtual Xbox 360 + physical ones in X-mode). Switch the output to DualShock 4 |
| Graphics issues on launch | The software-rendering fallback should cover it; update your GPU drivers |

---

> More documentation → [README](README.md) · [User manual](docs/MANUAL.md) ·
> [Technical reference](docs/TECHNICAL.md) · [Macro syntax](docs/MACROS.md)
