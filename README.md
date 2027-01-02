# PadsWay

[Leer en español](README.es.md)

## What it is

PadsWay is an application for managing and customizing PC game controllers through virtualization. It
accepts USB and Bluetooth controllers, hides them from the rest of the system with a driver called
**HidHide**, and presents a virtual one in their place, created by the **ViGEmBus** driver. That virtual
controller is an **Xbox 360** (XInput) or a **DualShock 4** (DirectInput), and you can customize it freely.

PadsWay sits between the controller and the rest of the system:

🎮 → **PadsWay** → 🖥️

You can change the type of input (make a Sony controller, which is DirectInput, show up as an Xbox one,
which is XInput, or the other way round), move buttons around, and add macros, profiles for different
games and even bots that automate tasks, to adapt the way you play to your taste.

## Advantages

- **Change what each button does without touching the game** or depending on other tools such as Steam
  Input.
- **Switch controllers in the middle of a game.** Some games have to be restarted if the controller
  disconnects (when its battery runs out, for example). With PadsWay the virtual controller stays
  connected and you only change the physical one.
- **Use non-Xbox controllers in modern games**, with no other tools and without the game having to
  support them.
- **And the other way round: Xbox controllers in games that don't support them**, such as old ones that
  only read DirectInput.
- **Use a controller in games that only support keyboard and mouse.**
- **Actions that depend on how far you push the stick or the trigger**: split its travel into ranges and
  assign an action to each one. For example, in Final Fantasy VII, with the stick pushed all the way, a
  macro presses the direction together with the run button: you run without touching that button.
- **Put the buttons the game leaves free to use**: in Castlevania, for example, one button for up +
  attack (secondary weapon).
- **Macros**: complex combos on a single button (Sub-Zero's fatality), or a turbo, a macro that repeats a
  button while you hold it down.
- **Make the most of the touchpad** on controllers such as the DualShock 4 or the DualSense: use it as a
  mouse, assign actions to areas of the touchpad, or trigger them with gestures.
- **Make the most of the gyroscope and the accelerometer**: move the controller to drive (as in Mario
  Kart) or to fly your ship (as in Lair). Hardly any PC game uses the touchpad or the gyroscope, because
  the standard is the Xbox controller, which has neither; with PadsWay, you can.
- **Lightweight**: it takes up very little space, doesn't affect the game's performance and has very low
  requirements (tested on a 1.44 GHz Intel Atom with 4 GB of RAM).
- **Installable or portable**: the installer includes the drivers; the portable version lives in a folder
  and needs you to install ViGEmBus and HidHide yourself.
- **Free and open source.**

## What it is not meant for

PadsWay is meant for local, non-competitive play. It isn't optimized for competitive gaming: it adds a
small delay to the controller's signal, even if you won't notice it.

> ⚠️ **In competitive online games it is very easy to get caught using it.** The virtual controller's
> identifier is a dead giveaway that it is virtual. If you don't want to get banned, don't use it there.

PadsWay has been tested without problems in non-competitive games from Steam, GOG, Epic, Prime Gaming and
other platforms.

---

## Requirements

| Dependency | Purpose |
|---|---|
| Windows 10/11 | Required APIs: HID, DirectX 11 |
| [ViGEmBus driver](https://github.com/nefarius/ViGEmBus/releases) **1.17 or later** (tested with 1.22.0) | Creates the virtual controller (Xbox 360 or DualShock 4). If you already had an older version, update it: the installer doesn't |
| [HidHide driver](https://github.com/nefarius/HidHide/releases) | Hides the physical controller from games to avoid double input |
| Screen | **1280×800 or larger.** The window opens at 1150×780 and needs that room, above all in width: the main panels only scroll vertically, so in a narrower window some controls get cut off |
| PC | Modest. Any GPU: DirectX 11, with fallback to DirectX 10 and to software rendering (WARP). Tested on a 1.44 GHz Intel Atom with 4 GB of RAM |
| Administrator rights | To install the ViGEmBus and HidHide drivers (only once). Not needed to use PadsWay afterwards |

> **ViGEmBus** and **HidHide** are by the same author (Nefarius). The **installer**
> (`PadsWay-v<ver>-setup.exe`) installs them for you if they are missing; with the **portable zip** you
> install them by hand, like any Windows driver — see [Installation](#installation).
> PadsWay controls them automatically — no need to touch their interfaces yourself.
>
> Building it yourself? → [For developers](docs/TECHNICAL.md#for-developers).

---

## Supported controllers

PadsWay is meant for **XInput** controllers (Xbox and licensed ones) and **DirectInput** controllers: old
controllers, controllers for Android or Linux, and the DualShock 4, the DualSense and their clones.

Nintendo controllers (connected directly) and the Steam Controller, old or new, are not supported for now;
they are planned for the future.

Many controllers have two modes: **D-mode** (DirectInput) and **X-mode** (XInput). PadsWay has been tested
with:

- **8BitDo Pro 3**: D-mode (USB and Bluetooth) and X-mode (2.4G receiver).
- **8BitDo Pro 2**: D-mode (USB and Bluetooth) and X-mode (USB and Bluetooth).
- **8BitDo Zero 2**: D-mode (USB and Bluetooth) and X-mode (Bluetooth).
- **Logitech F310**: D-mode and X-mode (wired).
- **Sony DualShock 4 v2**: USB and Bluetooth.
- **Sony DualSense**: USB and Bluetooth.
- **8BitDo GBros. Adapter** with a GameCube controller or a Wii Classic Controller: it shows up as an Xbox
  controller (XInput). Tested over USB and Bluetooth. It works, with these limitations:
  - PadsWay can't tell which controller is plugged into the adapter: both look the same. You set up only
    one; if you use both, set up the Wii Classic, which has more buttons.
  - With the GameCube controller, Z arrives as Select (it should be R1), and at the end of the L/R travel
    L1/R1 are pressed too. A game profile fixes it.
  - The Home button doesn't arrive over USB, and over Bluetooth it doesn't always respond.

> **Before you install, keep in mind:**
> - **There is no vibration**, with any controller.
> - **The DualShock 4 v1 doesn't work with the DualShock 4 output** with the factory settings: use the
>   Xbox output.
>
> More details and other workarounds in [Known limitations](docs/TECHNICAL.md#known-limitations).

---

## Installation

PadsWay is downloaded from the [Releases](https://github.com/pooka-v1/PadsWay/releases) page and comes in
two forms:

| | Installer (`PadsWay-vX.Y-setup.exe`) | Portable (`PadsWay-vX.Y-win64.zip`) |
|---|---|---|
| Drivers | **Installed for you** if missing | **By hand**, only once |
| Administrator rights | Yes (for the program and the drivers) | Only to install the drivers |
| Where the program goes | `C:\Program Files\PadsWay` | Wherever you unzip it |
| Where your settings go | `%LOCALAPPDATA%\PadsWay` | In its own folder, next to `PadsWay.exe` |
| Shortcuts | Start menu (and desktop, if you choose it) | None |
| Uninstalling | Settings > Apps > Installed apps | Delete the folder |

Which one to choose? The **installer** is the most convenient if you are going to use PadsWay on your own
PC. The **portable** version leaves nothing on the system except the drivers: good for trying it out, or
for carrying it on a USB stick.

### With the installer

1. Run `PadsWay-vX.Y-setup.exe`. Windows will ask for administrator rights.
2. Follow the steps. At the end, the installer adds **ViGEmBus** and **HidHide** if they aren't on the PC
   yet, silently and as part of the same installation. If they were already there, it leaves them alone.
3. If the last page offers to restart the PC, do it before playing: one of the drivers needs it to finish
   installing.

On the first launch, PadsWay copies the factory files that come with the program (controller layouts and
default settings) to `%LOCALAPPDATA%\PadsWay`. From then on it always works with that copy.

### With the portable zip

1. **Install the drivers** (only the first time), from their official pages:
   [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases) and
   [HidHide](https://github.com/nefarius/HidHide/releases). Restart if they ask you to.
   Versions validated with PadsWay: `ViGEmBus_1.22.0_x64_x86_arm64` and `HidHide_1.5.230_x64`.
2. **Unzip it into a folder you can write to**: `Documents`, the `Desktop`, or a folder of your own such
   as `C:\PadsWay`. **Not** in `C:\Program Files`: Windows doesn't let it save its settings there.
3. Run `PadsWay.exe`.

The folder contains an empty `portable.txt`. **Don't delete it**: it is what makes PadsWay keep its
settings in its own folder. Without it, PadsWay behaves like an installed copy and saves them to
`%LOCALAPPDATA%\PadsWay`.

### First launch

- The interface starts **in English**. To switch it to Spanish, close PadsWay, set `"locale": "es"` in
  `data/virtualpad.json` (inside your settings folder, see the table) and open it again.
- The controllers listed in [Supported controllers](#supported-controllers) come **already paired**, except
  the GBros. adapter. Any other one you set up with the
  [pairing wizard](docs/MANUAL.md#controller-pairing-wizard); the [quick start guide](QUICK_START.md)
  explains it step by step.

### Updating

- **Installer**: run the new version's installer over the old one, without uninstalling. Your settings,
  profiles and macros stay in `%LOCALAPPDATA%\PadsWay` and are not touched.
- **Portable**: unzip the new version into another folder and copy your files from the old one:
  `data/controllers.json`, `data/virtualpad.json`, `data/macros.json`, `data/pad_layouts.json` and the
  `data/profiles/` folder.

### Uninstalling

- **Installer**: from Settings > Apps > Installed apps. At the end it asks whether to delete your
  settings, profiles and macros too; if you say no, a later installation finds them intact.
- **Portable**: delete the folder.

In both cases the **ViGEmBus** and **HidHide** drivers **stay installed**, because other programs may use
them. If you no longer need them, remove them from Installed apps too.

---

## License

PadsWay is distributed under the [MIT License](LICENSE) — © 2026-2027 pooka-v1.

It builds on the work (also MIT) of [Nefarius](https://github.com/nefarius)
([ViGEmBus](https://github.com/nefarius/ViGEmBus), [HidHide](https://github.com/nefarius/HidHide)) and
includes the MIT libraries [Dear ImGui](https://github.com/ocornut/imgui),
[nlohmann/json](https://github.com/nlohmann/json) and [spdlog](https://github.com/gabime/spdlog).

### Trademarks

Xbox is a trademark of Microsoft; PlayStation, DualShock and DualSense, of Sony Interactive Entertainment;
Nintendo and Switch, of Nintendo; 8BitDo, Logitech and Steam, of their respective companies. These and all
other trademarks, logos and symbols that appear in PadsWay belong to their owners.

The controller drawings include symbols and logos of those companies (the △ ○ ✕ □ buttons, the Xbox
logo...) only to show what the real controllers look like, so that you can recognize each button. PadsWay
is an independent project: it is not affiliated with, sponsored by or endorsed by any of them. The MIT
license covers PadsWay's own code and images, not those trademarks.
