# PadsWay — User manual

[Leer en español](MANUAL.es.md)

How to use PadsWay, tab by tab. The technical details (JSON files, HID, formats) are in the [Technical
reference](TECHNICAL.md).

---

## Usage tips

- **Open PadsWay before your games and before Steam** (or Epic, GOG Galaxy, etc.). If one of those
  applications sees the physical controller before PadsWay hides it, it may hold on to it for a while: the
  game receives both the physical and the virtual controller, or the platform applies its own configuration
  on top of yours. It fixes itself when the application lets go of it, or if you close it and open it again.
- **Turn off Steam Input** for the games you play with PadsWay (in Steam: game properties → Controller), or
  globally in Steam's Controller settings. Steam Input also remaps buttons, and if both do it at once the
  result is hard to predict. PadsWay has been tested successfully with Steam Input active, but the result
  may vary from game to game.

---

## Engine tab — the active controller

This is the tab PadsWay opens with, and the one you will use every time you play: here you choose which
controller you use, with which profile, and what type of controller the game sees.

**Status**, at the very top:

- 🟢 **Connected - *controller name***: everything is running. That controller drives the virtual one.
- 🟡 **Select a controller** or **Waiting for device...**: there is no active controller yet. Pick one from
  the list, or connect one.
- 🔴 **Engine stopped**: PadsWay is not working (for example, the ViGEmBus driver is missing).

Below it, the **Status** line gives the details of what it is doing or why it failed.

**List of connected controllers.** There is only **one active controller at a time**, marked with `>`:
PadsWay is for **one player**, and the active controller is the one that drives the only virtual controller.

- **Activate** (on the other controllers) makes that one active, and PadsWay hides it from the rest of the
  system so that the game doesn't receive two signals at once: the physical controller's and the virtual
  one's. You can switch controllers in the middle of a game, for example if the one you were using runs out
  of battery: the game doesn't notice, because the virtual controller never disconnects.
- **Release** (on the active one) lets go of it without choosing another: it becomes available to the rest
  of the system again. The virtual controller stays connected, without moving, until you activate one.

**Game profile.** Choose the profile for the game you are going to play. With **(none)**, your Mapper
configuration is used. The change applies immediately, even in the middle of a game, and **(active:
*name*)** appears below. See [Game profiles](#game-profiles).

**Virtual output.** Choose whether games see an **Xbox** or a **DualShock** controller. It asks for
confirmation, because changing it disconnects the virtual controller and connects it again: close the game
first. See [Virtual output type](#virtual-output-type--xbox-360-or-dualshock-4).

> **XInput is capped at 4 controllers.** A game that reads *only* XInput sees at most 4 Xbox-type
> controllers, counting the virtual Xbox 360 ones and the physical ones with an Xbox identity (X-mode).
> Games and launchers that use GameInput or Steam Input don't have that cap. If you run into it, switch the
> output to DualShock 4 (below).

---

## Virtual output type — Xbox 360 or DualShock 4

The virtual controller can present itself to the system as one of two types:

| Type | Best for |
|---|---|
| **Xbox (XInput)** | Best compatibility with modern games. It is the default. |
| **DualShock (DirectInput)** | Old games, emulators, and having **more than 4 controllers** (XInput is capped at 4). |

You choose it in **Virtual output**, on the Engine tab. Changing it shows a confirmation dialog and is
applied **on the fly**: the virtual controller disconnects and reconnects, so **close any open game before
switching** or it will lose the controller.

> **There is no vibration for now**, with either output: what the game sends to the virtual controller
> doesn't reach yours. Neither do the light bar or the adaptive triggers of Sony controllers.

### Gyroscope, accelerometer and touchpad on the DualShock 4 output

Besides buttons, sticks, D-pad, analog triggers and the PS button, the virtual DS4 is a **replica** of the
physical controller's gyroscope, accelerometer and touchpad (two-finger surface, and click): it sends what
the physical sensors read, in the units and format of a real DualShock 4, so a game or emulator that reads
DS4 motion or touch sees a true DS4.

The view of the virtual DS4 (in blue, so that you don't mistake it for the physical one) shows the replica
live (gyroscope and fingers on the touchpad). The gyroscope and the touchpad surface can't be assigned on
the virtual side: the replica is automatic. The **touchpad click** can: it is one more virtual button, and
you can assign any button, D-pad direction, trigger, half-axis, range, gesture or zone to it (it only has an
effect with the DualShock output).

- **Only what isn't assigned is replicated.** A gyro/accel half-axis assigned to an action (mouse, stick,
  button...) doesn't exist on the virtual controller, just like a physical button assigned to something
  else. The touchpad surface is replicated only when it is unassigned; its click, as long as it isn't
  assigned.
- **A controller without a gyroscope or a touchpad** (Xbox, F310, Zero 2...) sends 0: the virtual DS4 looks
  like a DS4 that is still and untouched.
- **Each controller has its own motion sensitivity.** In the actions you assign (mouse, stick, buttons),
  calibration evens it out. In the virtual DS4 replica, calibration has no effect: with the DualShock 4 and
  the DualSense it is exact; with other controllers it may feel stronger or weaker (the 8BitDo Pro 3's
  accelerometer, for example, reads half of what a Sony one does), and you can correct it with a manual
  setting → [Technical reference](TECHNICAL.md#dualshock-4-output--motion-replica).
- **Steam shows less than PadsWay sends**: its controller view draws a single finger and none of the virtual
  DS4's gyro/accel. It does the same with a real DualShock 4 without PadsWay, so it is a limit of Steam:
  games and emulators that read the DS4 directly receive both fingers and the motion.

---

## Scanner tab

Shows what PadsWay reads from each controller **exactly as it arrives**, with no configuration or mapping in
between. Use it to check that a controller is read properly before pairing it, and to see what is going on
when a button or a stick doesn't respond as you expect.

> If a controller doesn't appear in the Scanner, PadsWay can't use it. Check the cable or the Bluetooth
> pairing in Windows.

**Controller list (left).** All the connected controllers and joysticks. It updates itself every second;
**Refresh** forces a search right away. For each one you see its name, its identifier (VID/PID) and, if it
is already set up, the name of its configuration.
- PadsWay's own virtual controller doesn't appear in the list.
- The same controller connected over USB and Bluetooth at once appears twice, once per connection.
- You can drag the divider between the list and the monitor to make either one wider.

**Monitor (right).** When you choose a controller from the list, you see everything it sends, live:

- **Header**: the controller's name and identifier. Below, in green, **Config: *name*** if it is already set
  up, or in yellow **No config** if it isn't yet: it needs to go through the [pairing
  wizard](#controller-pairing-wizard).
- **Hat**: the D-pad, as a compass.
- **Buttons**: 32 numbered boxes that turn green when pressed. The number is the one the controller itself
  gives each button, and it doesn't have to follow the order in which they are placed.
- **Axes**: one bar per axis, from -1 to +1 — sticks and analog triggers. A stick at rest almost never reads
  exactly 0: that is normal, and it is what the dead zone in the [Calibration panel](#calibration-panel) is
  for.
- **Gyro/Accel (IMU)**: when you choose the controller, PadsWay spends a few moments looking for its
  gyroscope and accelerometer (**Detecting... %**). If it finds them, it shows up to 6 bars that move as you
  turn the controller. It is a quick look to find out whether the controller has motion sensors; the real
  calibration is done by the wizard.
- **Touch**: the fingers on the touchpad (DualShock 4, DualSense) and their position. On a controller that
  is set up, **Offset** is already filled in; there is no need to touch it.
- **Raw bytes**: everything the controller sends, byte by byte. Only for diagnostics, or for investigating a
  controller PadsWay doesn't know yet ([Technical
  reference](TECHNICAL.md#how-to-find-the-mapping-of-a-new-controller)).

The Scanner can also show the active controller while you are using it: it reads the same thing as the
engine, without interfering with it.

---

## Pads tab

Shows the active controller live and is the way in to everything you configure on it. If there is no active
controller, **Waiting for device...** appears instead of the drawings: choose one on the [Engine
tab](#engine-tab--the-active-controller).

**The two controllers.** On the left, the **physical controller**: the buttons you press light up and its
sticks move, exactly as they arrive from the controller. On the right, after the arrow, the **virtual
controller**: what games receive after applying your configuration and the active profile. Comparing them is
the quickest way to check an assignment: if you press a button and a different one lights up on the virtual
controller, that is what the game will see. The virtual one is drawn as an Xbox controller or as a DualShock
4, depending on the [virtual output](#virtual-output-type--xbox-360-or-dualshock-4) you chose.

> **The letters on 8BitDo controllers.** The Pro 3 is drawn and responds like an Xbox controller (A at the
> bottom). The Pro 2 and the Zero 2 follow the Nintendo letters printed on them (B at the bottom). If you
> prefer it the other way, change it in the [Mapper](#mapper).

**The four buttons at the top** open each part of the configuration:
- **Mapper**: changes the controller's default behavior, the one it has whenever no game profile is active.
  For example, an 8BitDo Pro 2 has its face buttons placed as on a Switch; with the Mapper you can make them
  respond by position, as on Xbox: the bottom one (B) acts as A, the right one (A) as B, the top one (X) as
  Y and the left one (Y) as X. See [Mapper](#mapper).
- **Game Profiles**: change the controller's behavior for a specific situation, usually a game. For example,
  making a button that game doesn't use launch a macro designed for it. See [Game profiles](#game-profiles).
- **Macros**: the macro library; macros can be used both in the Mapper and in profiles. See [Macro
  library](#macro-library).
- **Calibration**: adjusts the physical controller. For example, correcting a stick's drift with its dead
  zone, adjusting the gyroscope and the accelerometer, or limiting a trigger's travel. See [Calibration
  panel](#calibration-panel).

> **While the Mapper or Game Profiles is open, the virtual controller is locked.** It doesn't respond to
> anything: no buttons, sticks, macros, keys, clicks or bots. If you have a game open, it will look as if
> the controller had stopped working, but it isn't a fault: it works again when you close them. You can't
> test your changes there either; you see them when you go back to the Pads view.

**Latest actions.** Below the controllers, the last four special actions that were launched, each type in
its own color: macros (`[MACRO]`, yellow), bots (`[BOT]`, blue when turned on and orange when turned off),
keys (`[KB]`, cyan) and mouse clicks (`[MOUSE]`, green). It lets you confirm that a macro or a bot really
fired.

### Mapper

The controller's default behavior is defined when you pair it with the [wizard](#controller-pairing-wizard).
The Mapper alters it: it changes what each button, D-pad direction, stick, trigger, touchpad or motion
sensor does when no game profile is active. Each controller has its own mapping.

You see the same two controllers as in the Pads view: the **physical** one on the left and the **virtual**
one on the right. A frame marks the side you have to act on, and below the controllers a yellow text says
what to do next.

**Assigning something, in two steps:**

1. **Choose what you want to change (the source)**, in one of these ways:
   - With the mouse, click that element on the drawing of the physical controller.
   - Or use it on the controller, **holding it all the way** until it is selected:
     - a button;
     - a D-pad direction;
     - a trigger;
     - a stick direction;
     - a gyroscope direction, by moving the controller (here you don't have to go all the way: see [The six
       directions](#the-six-directions));
     - the touchpad, by touching it (without pressing it: pressing it is one more button).
2. **Choose what it will do (the target)**:
   - If it is something on the virtual controller (a button, a D-pad or stick direction, a trigger), click
     it on the drawing of the virtual one, or press that same button on the physical controller. That is how
     you swap buttons, as in the Pro 2 example.
   - Otherwise, choose it in the menu that appears below:
     - **Gamepad**: the same as clicking on the virtual controller.
     - **Macro**: a macro from the [library](#macro-library). You can also create or edit one on the spot
       with **Edit inline...**.
     - **Keyboard**: a key or key combination. Press the keys and then **Assign**; **Clear** removes the
       keys captured so far, and **L1+R1** or **A+B** on the controller cancels.
     - **Mouse**: a click (left, right, middle, back or forward).
     - **Mouse Move**: moves the cursor. See [Mouse movement](#mouse-movement--stick-gyroscope-or-touchpad).
     - **Bot**: a [bot](#bots).
     - **Ranges**: splits the travel into zones and gives each one its own action. See [Analog to
       digital](#analog-to-digital--sticks-triggers-and-motion-as-buttons).

**What can be assigned to each thing:**

| Source | Button | D-pad | Trigger | Stick | Macro | Keyboard | Mouse click | Mouse move | Bot | Ranges |
|---|---|---|---|---|---|---|---|---|---|---|
| Button | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | |
| D-pad direction | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | |
| Trigger | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | ✓ |
| Stick direction | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Gyroscope / accelerometer | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Touchpad: zone | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | |
| Touchpad: gesture | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | ✓ | |

- Inside a range you can assign the same things as in its row, except Ranges and Mouse move. A trigger as
  the target of a range only gives 0 or the maximum.
- The whole touchpad can also act as a stick (left, right or both) or as a mouse. See [Touchpad](#touchpad).

**To give a button its original function back**, assign it its own button as the target: for example, A → A.
The gyroscope, the accelerometer and the touchpad also have a **Clear** button that removes the assignment.

You don't need the Mapper to **invert an axis**: use the **Invert** checkbox in the [Calibration
panel](#calibration-panel).

**Components that don't exist on the virtual controller** (back paddles, L4/R4...) can't be a target:
neither an Xbox controller nor a DualShock 4 has them, so they wouldn't reach any game. If you press one of
them on the physical controller in step 2, the help text warns you in red. What you can do is use them as a
**source** and assign them anything else: a virtual button, a macro, a key, a click or a bot.

The touchpad and the gyroscope/accelerometer have their own options: see [Touchpad](#touchpad) and
[Gyroscope / Accelerometer](#gyroscope--accelerometer-imu).

**Save** applies the changes and goes back to the Pads view. **← Back** goes back **without saving**: you
lose everything you have changed since you opened the Mapper.

### Gyroscope / Accelerometer (IMU)

Some controllers have motion sensors: a **gyroscope**, which measures how fast you turn the controller, and
an **accelerometer**, which measures which way it is tilted. Of the ones PadsWay comes set up for, the
8BitDo Pro 3, the DualShock 4 and the DualSense have them. The Pro 2 has a gyroscope too, but today it
doesn't send it reliably (it did work in D-mode at some point, and then stopped). With PadsWay, moving the
controller can do the same as a button or a stick: steering in a racing game by tilting the controller,
aiming by moving it, launching a macro with a gesture...

**Before you use it**, the controller has to be paired with its gyroscope calibrated. The ones that come
with PadsWay already are; for a new one, the [wizard](#3-press-each-button) does it. The dead zone, the
travel and the inversion of each axis are adjusted in the [Calibration panel](#calibration-panel), as with a
stick.

#### The six directions

In the [Mapper](#mapper) (and in game profiles), the gyroscope appears on the drawing of the physical
controller with six arrows, one per direction:

| Direction | Movement |
|---|---|
| **Forward** / **Backward** | Tilting the controller away from you or towards you. |
| **Right** / **Left** | Tilting it to one side. |
| **Turn clockwise** / **counter-clockwise** | Turning it like a steering wheel, with the controller upright facing you (lying flat, it is turning it flat on the table). |

Each direction is assigned separately, like those of a stick. To choose one as the source, click its arrow,
or do it with the controller, starting from flat:
- **Tilts** (forward, backward, right, left): tilt it and keep it tilted, **without reaching vertical**. If
  you go too far, it isn't selected: put it flat again and repeat. The controller needs an accelerometer for
  this; if it doesn't have one, choose them with the mouse.
- **Turns**: turn it firmly in that direction.

#### Gyroscope or accelerometer

When you choose a direction (except the steering wheel turns), two buttons let you pick which sensor drives
it. The difference is very noticeable:

- **Gyro** (gyroscope) responds **while the controller is moving**, and goes back to rest as soon as you
  stop it, even if you leave it tilted. It works well for aiming or for quick gestures.
- **Accel** (accelerometer) responds to **how much it is tilted**, and holds while you keep it tilted. It
  works well for driving: tilting to the right and holding means turning right.

Choose the sensor **before** assigning the action: if you don't touch anything, an unassigned direction uses
**Gyro**. Each direction uses only one sensor at a time.

Only the gyroscope measures the steering wheel turns, so there is nothing to choose there.

#### What you can assign to it

The same as to a stick direction (see the table in [Mapper](#mapper)):
- **A button, a key, a macro, a click or a bot**: triggered when you move the controller in that direction.
  To require more movement, or to have several actions depending on how far you move it, use
  [Ranges](#ranges).
- **A stick direction or a trigger**: the more you move it (or tilt it), the more the stick moves. With
  **Accel** on Right → left stick right and Left → left stick left, tilting the controller sideways steers
  the car.
- **Mouse Move**: moves the mouse cursor. See [Mouse
  movement](#mouse-movement--stick-gyroscope-or-touchpad).

**Clear** removes the assignment of the selected direction.

> With the DualShock 4 output, the directions you leave unassigned reach the virtual DS4 as its own
> gyroscope and accelerometer (see [Gyroscope, accelerometer and touchpad on the DualShock 4
> output](#gyroscope-accelerometer-and-touchpad-on-the-dualshock-4-output)). The Xbox output has no motion
> sensors: there, only the actions you assign count.

### Touchpad

The DualShock 4 and the DualSense have a touchpad: a touch surface that can also be pressed. PadsWay treats
it as **two separate things**:

- **The click**: pressing the touchpad. It is one more button, and is assigned like any other.
- **The surface**: where your finger is and how you move it. It has its own **modes**.

Before you use it, the controller has to be paired with its touchpad calibrated: the
[wizard](#3-press-each-button) does it. The usable edge of the surface is adjusted in the [Calibration
panel](#calibration-panel).

#### Choosing it in the Mapper

In the [Mapper](#mapper) (and in game profiles), the touchpad on the drawing has two icons:

- **The finger** (left half) opens the surface. You can also select it by touching the controller's
  touchpad.
- **The button** (right half) selects the click, which is assigned like a normal button.

#### The surface modes

When you open the surface you get five buttons; the active one is highlighted:

| Mode | What it does |
|---|---|
| **Mouse Move** | Moves the cursor, like a laptop touchpad. There is nothing else to adjust: press **Assign**. |
| **Analog** | The touchpad acts as a stick: the center of the surface is the stick at rest, and the further away you go, the more it tilts. Choose **Left Stick**, **Right Stick** or **Both** (the left half moves the left stick and the right half the right one, each with one finger) and press **Assign**. |
| **Gesture** | Sliding one finger, or two, in a direction performs an action. See below. |
| **Zones** | The surface is divided into zones, and touching each one performs an action. See below. |
| **Clear** | Unassigned: the surface does nothing. |

> With the [DualShock 4 output](#gyroscope-accelerometer-and-touchpad-on-the-dualshock-4-output), an
> unassigned surface isn't lost: it reaches the virtual DS4's touchpad as it is. With any other mode, the
> game no longer sees the touchpad.

#### Gestures

There are 14 gestures, in a row of icons; hover the mouse over each one to see its name:

- **One finger**, in 8 directions: up, down, left, right and the four diagonals.
- **Two fingers together**, up or down.
- **Pinch**: closing both fingers towards the center, or opening them towards the edge.
- **Twist**: one finger goes up and the other down, either way round.

Choose a gesture and assign it an action: a controller button, a macro, a key, a click or a bot. The gesture
is triggered as soon as PadsWay recognizes it, without waiting for you to lift your finger, and stays active
while you keep your finger on the touchpad: if you assign it a button, it counts as holding it down.

#### Zones

1. Choose a **template** from the list: **Single zone**, **Left / Right**, **X cross (4)**, **+ cross (4)**,
   both crosses with a circle in the center (5), **2x3 grid (6)** and an 8-direction **Compass**, without a
   center or with one (9).
2. The zones are drawn on the touchpad. Click one and assign it an action: a controller button, a macro, a
   key, a click or a bot.

Changing the template deletes the zones' actions, because the zones are no longer the same.

Touching the dead edge you leave in Calibration doesn't trigger any zone: it doesn't count as the nearest
one. Gestures are similar: they aren't recognized while your finger is on that edge.

#### In game profiles

Everything about the touchpad can be changed in a [game profile](#game-profiles): the mode, the Analog
stick, the template and its zones, and the gestures. That way one game can use the touchpad as a mouse and
another as buttons. What doesn't change per profile is the calibration, which belongs to the controller.

How to set up a new controller with a touchpad → [Technical
reference](TECHNICAL.md#touchpad--setting-up-a-new-controller-with-touch).

---

## Mouse movement — stick, gyroscope or touchpad

A stick, the gyroscope or the touchpad can move the mouse cursor: for games that are played only with the
mouse, or for aiming by moving the controller.

**With the touchpad** it works like a laptop's: choose the touchpad as the source in the [Mapper](#mapper)
(or in a game profile), choose the **Mouse Move** mode and press **Assign**. There is nothing else to
adjust. See [Touchpad](#touchpad).

**With a stick or the gyroscope** you assign it like this, in the Mapper or in a game profile:

1. Choose a direction of the stick or the gyroscope as the source.
2. In the menu below, choose **Mouse Move**.
3. Adjust **Speed** (the cursor's speed) and **Axis** (**X** horizontal, **Y** vertical). The gyroscope also
   has an **Invert** checkbox, to make the cursor go the opposite way.
4. Press **Assign**. The whole axis is assigned: one direction is enough, the opposite one is assigned for
   you.

**The speed** is how far the cursor travels in one second with the stick all the way, in pixels per second.
It feels the same on any controller. The slider goes from 100 to 18000; **Ctrl+click** on it lets you type
an exact value, even outside that range. It could only fall short on a huge monitor, above 4K: the range can
be extended ([Technical reference](TECHNICAL.md#mouse-movement--json-format)).

**Known problems**

- **The cursor moves by itself.** A stick at rest is never exactly at 0, and the mouse adds no dead zone of
  its own. In the [Calibration panel](#calibration-panel), raise that stick's center dead zone until the
  green dot always stays gray with the stick released.

---

## Analog to digital — sticks, triggers and motion as buttons

Any analog source (a trigger, a stick or gyroscope direction) can trigger a digital target: a button, a
D-pad direction, a key, a macro, a mouse click or a bot.

- **Assigned as a whole, the entire travel counts as pressing.** It triggers as soon as it leaves rest, past
  a 10% margin that only protects against noise. On sticks that margin is counted after the dead zone, so a
  stick that jitters inside it never presses anything. If a stick still presses by itself, raise its dead
  zone in the [Calibration panel](#calibration-panel).
- **To make it trigger later, or for several actions along the same travel, use Ranges.**

### Ranges

**Ranges** is in the Mapper's target menu (and in the profiles') for triggers, sticks and the gyroscope. It
opens a window with a bar that represents the travel:

- **Split** divides the travel into **equal** zones, from 10% to the end. Each time you press it, it adds a
  zone and divides again; the maximum is 10.
- **Click a zone** on the bar to select it, and assign it an action: **Gamepad**, **Macro**, **Keyboard**,
  **Mouse** or **Bot**. A trigger as the target of a range only gives 0 or the maximum, and **Macro** only
  offers the ones saved in the [Macro library](#macro-library).
- **Remove zone** deletes the selected zone (and divides again); **Clear action** leaves it empty.
- An empty zone does nothing, and only the zone the trigger or stick is in is active: when you move on to
  the next one, the previous one's action is released.

Examples:
- **Only when fully pressed**: 10 zones, with an action only in the last one (from 91% to 100%).
- **Two actions on one trigger**: 2 zones, a different action in each half; halfway through the travel the
  first one is active, and fully pressed, only the second.

---

## Game profiles

A game profile is a layer of changes **on top of the Mapper**, designed for a specific game. It only stores
what you change in it: everything else keeps working as in the Mapper. If you later change something in the
Mapper that the profile doesn't touch, the profile picks it up too.

**One profile works for all your controllers.** It isn't stored per controller, but by the Xbox button each
one produces in the Mapper. If you make A launch a macro in a profile, it will be launched by whichever
button acts as A on any controller you use with that profile. On a PlayStation controller the equivalence is
by position: Cross acts as A, Circle as B, Square as X and Triangle as Y (unless you changed it in the
Mapper). Buttons with no Xbox equivalent (paddles, L4/R4...) are stored by their name, so they only count on
controllers that have them.

**What your controller doesn't have is ignored.** If a profile assigns something to a button, a gyroscope or
a touchpad that the active controller doesn't have, that assignment simply does nothing; the rest of the
profile works as usual. You can use the same profile with a DualSense and with a controller without a
touchpad, without touching anything.

### Create and edit a profile

It opens with the **Game Profiles** button on the [Pads tab](#pads-tab). You edit it on the active
controller, with the same two controllers and the same steps as the [Mapper](#mapper): everything you can
assign there can be assigned in a profile too. What the profile doesn't change is shown as it is in the
Mapper.

When you enter, the profile that is active on the Engine tab opens. If there is none, **— New profile —**
opens: a profile that hasn't been created yet.

> **A new profile doesn't exist until you press Create**, and it needs a name for that. You can assign
> things before naming it, but if you leave with **Back** or pick another profile in the drop-down without
> having created it, those assignments are lost without warning. The safest way: type the name and press
> **Create** right at the start, and then save as you go.

In the top row:
- **The profile drop-down**: choose one to edit it, or **— New profile —** to create another.
- **Name**: the name it has in the lists. For a new profile, type it and press **Create** (you need an
  active controller). For an existing one you can change it and save.
- **Save** and **Delete** (asks for confirmation; it can't be undone).
- **Profile bot**: a bot that turns on by itself while the profile is active, and turns off when you remove
  it. See [Bots](#bots).

When you save, **Saved** appears. If the profile is active at that moment, the changes apply immediately,
without reconnecting the controller.

### Activate a profile

On the [Engine tab](#engine-tab--the-active-controller), choose the profile in **Game profile:**. It applies
to the active controller on the spot, and **(active: name)** appears below in green. To go back to the
Mapper's behavior, choose **(none)**. Only one profile is active at a time, and PadsWay doesn't remember it
when it closes: the next time you open it, it starts without a profile.

> Each profile is stored as its own file; the format is in the [technical
> reference](TECHNICAL.md#game-profiles--json-format).

---

## Macro library

A macro is a sequence of presses on the virtual controller that is launched with a single action: a fighting
game combo, a full spin of the stick, rapid fire on a button... They are stored in a shared library, and any
macro can be assigned from the [Mapper](#mapper) or from a [game profile](#game-profiles), on any
controller.

It opens with the **Macros** button on the [Pads tab](#pads-tab).

### The library

On the left, the list of macros in alphabetical order, each with the beginning of its text below its name.
When you choose one, its **Preview** appears on the right: its steps drawn with the button icons.

- **New**: opens the editor with an empty macro.
- **Edit**: opens the selected macro.
- **Copy**: opens the editor with a copy of the selected macro (with " Copy" at the end of its name), to
  make a variant without touching the original.
- **Delete**: removes it from the library (asks for confirmation; it can't be undone).

### The editor

At the top, the macro's **Name**, **Save** and **Cancel**, and a message in green (**Valid**) or in red that
says whether the macro can be saved. **Save** is only enabled with a name and a valid macro, and you can't
reuse another macro's name. Once saved, the macro can be used right away, without restarting.

Below, from top to bottom:

**The available actions**, in sections. Each icon is an action that can be part of a step:
- **Buttons**: A, B, X, Y, bumpers, triggers, stick clicks, Start and Select.
- **D-pad**: the 8 directions of the D-pad.
- **Analog**: the 8 directions of each stick, in two rows (**L** and **R**).
- Next to the D-pad and each stick, some shortcuts that add several steps at once:
  - **Spin CW / CCW**: one full turn, clockwise or counter-clockwise (8 steps of 30 ms).
  - **Quarter circle** and **half circle**, right or left: the typical fighting game motions (steps of 40
    ms).
- **Macros**: **Insert macro...** adds a copy of another macro from the library at the end. It is a copy: if
  you change the original later, this one doesn't change.

**The sequence**: the macro's steps, in order, from left to right.
- **Click an action** and a new step with it is added at the end.
- **Click a step** to select it. With a step selected, clicking an action adds it to that step (they are
  pressed at the same time, for example Down + A); clicking the same action again removes it from the step.
  If a step runs out of actions, it disappears.
- **To select several steps in a row**, click the first and then the last. Click a selected step again to
  deselect it.

**The controls for the selected step**:
- **Hold ms**: how long the step is held, in milliseconds. With 0 the default time is used.
- **Add Wait**: adds a pause at the end, of the milliseconds you enter next to it. If you select a pause in
  the sequence, that same field changes its duration.
- **Repeat**: choose how the step, or the selected group of steps, is repeated and press **Create repeat**:
  - **Loop (ms)**: repeats for a period of time. In **Duration (ms)**, enter how long the loop lasts, in
    milliseconds.
  - **N times in (ms)**: repeats a number of times within a period of time. In **Duration (ms)**, enter the
    time it has to repeat, and in **N (times)**, how many repeats. For example, 5000 and 5 spreads 5 repeats
    over 5 seconds: one per second.
  - **While held**: repeats while you hold down the button that launches the macro.
  - **Toggle**: one press starts it and the next one stops it.

  These last two only work on the whole macro: select all the steps before pressing **Create repeat**.
- **Delete step** (or **Delete range**, with several selected) and **Clear all**.

**The macro's text** (the **DSL** section): the same macro written as text, which updates itself as you
build the steps. You can also type or paste it by hand, for example a macro copied from someone else. If
what you write can't be shown as steps (very elaborate macros), the sequence is hidden and clicking an
action adds it to the end of the text. Below, **DSL Reference** opens a cheat sheet of the format.

> The text format, with all its options and tested examples (fighting game combos, rapid fire, spins...), is
> in [Macro syntax](MACROS.md).

---

## Bots

A macro always repeats the same sequence, without knowing what is going on in the game. A **bot** is a small
program added to PadsWay for what a macro can't do: deciding **when** to act. For example, watching the
screen and pressing a button at the right moment, to automate a repetitive task.

> **For now there is only one bot, and it is a first example.** **LightningBot** dodges the lightning in
> Final Fantasy X's Thunder Plains: it watches the brightness of the screen and, when it detects the flash
> that announces a bolt, presses A. To be honest, it is far from perfect: it may miss some dodges.

**Installing a bot.** Each bot is a `.dll` file. Inside the `data` folder next to `PadsWay.exe`, create a
`bots` folder if it doesn't exist, copy the file there and restart PadsWay: bots are loaded at startup.
<!-- TODO: where to download LightningBot.dll (not available anywhere yet). -->

**Using a bot.** There are two ways:
- **Assigning it to a button**, in the [Mapper](#mapper) or in a [game profile](#game-profiles): choose
  **Bot** as the action and pick the bot from the list. It works with any source in the Mapper's table: a
  button, a D-pad or stick direction, a trigger, the gyroscope, a touchpad zone or gesture, or a zone in
  [Ranges](#ranges). Each press turns it on or off.
- **As the profile's bot**: in [Game Profiles](#create-and-edit-a-profile), **Profile bot** selects a bot
  that turns on by itself while that profile is active.

Each time a bot turns on or off it appears in the latest actions of the [Pads tab](#pads-tab) (`[BOT]`, blue
when turned on and orange when turned off). Changing the profile or the controller turns off any bots that
are on; if the new profile has a bot, that one is turned on.

---

## Calibration panel

It opens from the [Pads tab](#pads-tab) with the **Calibration** button, and adjusts the **active
controller**. It corrects how the controller's signal arrives, before PadsWay decides what each thing does:
a stick that doesn't quite return to the center (drift), a trigger that never reaches the end, a gyroscope
that is too sensitive... You don't deal with buttons here, only with what has travel: triggers, touchpad,
sticks, gyroscope and accelerometer. What each one does is changed in the [Mapper](#mapper).

At the top are **Back**, **Save** and the controller's name. The triggers always appear; the touchpad, only
if the controller has one. If a stick or the motion sensors are missing, a message says so in their place.

### The two settings: inner and outer

Each axis has two marks that you drag with the mouse, with their values below:

- **In (dead zone)**: movement below this mark doesn't count. This is what removes drift: if the stick at
  rest stays slightly off center, raise In until it covers it.
- **Out (maximum)**: from this mark on, the axis already counts as full travel. If a stick or a trigger
  doesn't reach 100% even when you push it all the way, lower Out to where it does reach.
- **Current**: what the controller reads at that moment.

**Current** is shown on the drawing in three colors: **gray** inside the dead zone, **green** in the useful
travel and **orange** beyond the maximum. The touchpad has no gray, because it has no dead zone.

### Each component

In the order they appear, from top to bottom and from left to right:

- **Triggers**: a bar with the two marks.
- **Touchpad**: a cross with only the maximum of each axis; it has no dead zone in the center. The mark
  moves on both sides of the axis at once (left and right, top and bottom) and leaves a dead edge all
  around, in the same proportion on both sides. Use it to reduce the sensitive area, for example if you
  brush the edge while holding the controller: a touch there doesn't move the cursor or trigger zones or
  gestures. In Analog mode, on that edge the stick is at its maximum. It can also go beyond the edge (up to
  120%), if the wizard's calibration fell short and your finger doesn't reach 100% at the edge.
- **Sticks**: two circles; the inner one is In and the outer one Out. Below, **Invert X** and **Invert Y**
  flip each axis.
- **Gyroscope**: a sphere with a cross. The vertical mark is pitch (tilting forward or backward), the
  horizontal one is roll (tilting to one side), and the arc at the top is the steering wheel turn (with the
  controller upright, facing you). Each one has its marks and its invert checkbox. Here Out can go past the
  inner circle: below it makes the gyroscope more sensitive, and above it, less.
- **Accelerometer**: the same, without the arc.
- **Accel Z**: if the controller measures it, a vertical bar next to the accelerometer, also with its marks
  and its invert checkbox. It shows whether the controller is face up or face down; it isn't a gesture and
  can't be assigned to anything.

### Saving

Nothing changes until you press **Save**: if you leave with **Back** without saving, you lose whatever you
changed. The invert checkbox does show on the drawing right away, so that you can check the direction before
saving.

Calibration belongs to the controller, not to a profile: it applies to the Mapper and to every game profile.
Where it is stored → [Technical reference](TECHNICAL.md#adding-a-new-controller--datacontrollersjson).

---

## Layout editor

A **layout** is the drawing of a controller: where each button, stick and D-pad is, and which image it is
drawn with. PadsWay uses it in two places:
- On the [Pads tab](#pads-tab), to draw the physical controller and light up what you press. The virtual
  controller has its own too: `xbox_one` or `dualshock4_virtual`, depending on the [virtual
  output](#virtual-output-type--xbox-360-or-dualshock-4).
- In the [pairing wizard](#controller-pairing-wizard), which goes through the elements of the layout and
  asks you to press each one on the controller.

PadsWay already comes with the layout of every controller it supports. **You only need the editor for a
controller that doesn't have a layout yet**, or to touch up the drawing of an existing one. It opens on the
**Layout** tab.

> **The `xbox_one` and `dualshock4_virtual` layouts draw the virtual controller**: if you delete or change
> them, the drawing of the virtual controller on the Pads tab changes (or disappears).

### Before you start — your own images

The editor doesn't draw: it places images. To draw a controller with your own design, first prepare the
images as PNG (with a transparent background, except the background ones) and copy them to the `images`
folder next to `PadsWay.exe`, each in its subfolder:

| Folder | What goes there |
|---|---|
| `templates` | The two background images: the controller's front edge and its face. |
| `buttons` | Buttons and triggers. |
| `cross` | The four D-pad directions, one image per direction. |
| `analogics` | The sticks. |
| `decorations` | Decorations (logo, USB port...) and button overlays (the letter or symbol that goes on top). |

- **Backgrounds**: the front area is 480 × 200 px and the top area 480 × 320 px. The image is stretched to
  fill its area, so at that exact size it looks neither distorted nor blurred.
- **Buttons and decorations**: when you choose the image, the element takes its size. Make them the size you
  want to see them on the drawing.
- **Restart PadsWay** after copying new images: the image list is read once per session.
- With PadsWay **installed** in `Program Files`, copying into `images` asks for administrator rights. The
  portable version doesn't need them.

The images that come with PadsWay are in those same folders: they serve as examples of size and style, and
you can mix them with yours. They were all drawn by hand with [Krita](https://krita.org), a free and open
source drawing program, in case you are looking for one to make your own. The ones with Xbox, PlayStation or
other brands' symbols or logos are there only to represent the real controllers; they belong to their
companies ([Trademarks](../README.md#trademarks)).

### Opening, creating and copying

On the left, the **Layouts** list. Clicking one opens it in the editor; if the one you had open has unsaved
changes, it asks for confirmation before switching.

- **New**: starts an empty layout, with the two background areas (front and top) already in place.
- **Copy**: duplicates the selected layout and asks for the new one's name right away. It is the quickest
  way to make one for a controller similar to another that already exists.

A new or copied layout doesn't exist until you save it: when you press **Save** it asks for its identifier,
which can't be the same as another layout's.

### The canvas

In the middle, the controller at actual size, in two areas: **FRONT** at the top (the controller's front
edge, where the triggers and the shoulder buttons are) and **TOP** below (the controller's face, seen from
above).

- **Click** an element: selects it, and its properties appear on the right. You can also select it in the
  **Elements** list on the left.
- **Drag**: moves it.
- **Arrow keys**: move it pixel by pixel, for fine adjustment (after clicking on the canvas).

The two background areas can be selected to change their image, but they don't move.

### Adding and removing elements

With a layout open, the buttons on the left add an element in the middle of the top area; from there you
drag it into place:

| Button | What it is for |
|---|---|
| **+ Button** | A button or a trigger. |
| **+ D-pad** | A normal D-pad, with one image per direction. |
| **+ Analog D-pad** | A D-pad that the controller sends as if it were a stick (e.g. the 8BitDo Zero 2). |
| **+ Stick** | A stick, with its click. |
| **+ Decoration** | A decoration with no function: logo, USB port, a label... |
| **+ Gyro** | An indicator that moves when you turn the controller. It has no image. |
| **+ Touchpad** | The touch surface (DualShock 4, DualSense). |

To remove one, select it and press **Delete element** (in red, at the bottom right).

### Properties

On the right, those of the selected element. Which ones appear depends on the type:

- **ID**: the element's name. The list suggests the usual ones (`btnA`, `leftStick`, `dpad`...), and below,
  in **Custom**, you can type another.
- **View**: a label with the area it belongs to, **Front** or **Top**. Changing it doesn't move the element:
  where it is drawn depends on its position.
- **Position / Size**: position (`cx`, `cy`) and size (`w`, `h`) in pixels. You can drag them with the mouse
  or type them. **Keep aspect ratio** changes height and width together. Sticks and the gyroscope have
  `size` (diameter) and `max_offset` (how far it shifts when it moves) instead; D-pads, `scale`.
- **Images**: the element's image (one per direction, on D-pads). The list groups them by folder; for
  decorations, the ones in `decorations` come last. On a button or a decoration, choosing an image sets the
  element to the image's size. Buttons and decorations also accept an **overlay**, a second image on top
  (the letter or the symbol); on buttons, with its own scale.
- **State / States**: which controller input lights up or moves the element. A button has one; a stick, its
  two axes and its click; a D-pad, its four directions; an analog D-pad, its two axes and a threshold
  (`thr`: how far you have to move it for it to light up); the gyroscope, its three axes. Without a state,
  the element is drawn but never lights up. **This is what the wizard uses to know what to ask you for**: an
  element without a state isn't paired.
- **Colors**: **Base** (at rest) and **Act** (pressed); on buttons, two more for the overlay. Decorations
  only have **Base**, background areas a **Tint**, and the gyroscope none.

### Saving a layout

- **Save** saves the layout, and the Pads tab draws it with the changes right away.
- **Discard changes** closes the layout without saving what you changed.
- **Delete layout** removes it, after confirmation. It can't be undone.
- **Pair controller** opens the [wizard](#controller-pairing-wizard) with the open layout. **Save the layout
  first**, above all if it is new or copied: otherwise, the controller ends up paired with a layout that
  doesn't exist.

The file where layouts are stored and its backup copy → [Technical
reference](TECHNICAL.md#layouts--datapad_layoutsjson).

---

## Controller pairing wizard

Pairing means teaching PadsWay a controller: which button is which, which axis moves each stick, where its
gyroscope and its touchpad are. You do it once per controller and mode (D-mode and X-mode are two separate
pairings). The controllers PadsWay already supports come paired: you need the wizard for **a new
controller**, for **a new connection** of one you already have (see below) or to **redo** a pairing that
went wrong.

**How to open it.** From the [Layout editor](#layout-editor): open the layout that matches your controller
in the list (or create one and save it) and press **Pair controller**. The wizard goes through the elements
of that layout, so the layout has to be that controller's.

You can **Cancel** at any time: nothing is saved until the last step.

### 1. Choose the controller

The list shows the connected controllers, with their identifier (VID:PID) and their connection (USB or BT).
If yours doesn't appear, connect it and press **Refresh**. The same controller over USB and over Bluetooth
appears twice: choose the connection you want to pair.

**One controller, several connections.** Many controllers identify themselves differently over USB, over
Bluetooth or through their receiver: to PadsWay, each connection is a new controller. There is no need to
map it again: when you pair the second connection with the same layout and the same mode, the wizard offers
to **use the mapping** of the first one (see step 2). With another mode it is a different pairing, because
the controller has different buttons in each mode.

Sony controllers (DualShock 4, DualSense) identify themselves the same way over USB and over Bluetooth: once
paired over one connection, they work over both.

### 2. Name and mode

- **Display name**: the one you will see on the Engine tab and in the Scanner. You can change it.
- **Controller mode**: **D-mode** (generic HID / DirectInput, also PlayStation controllers), **X-mode**
  (Xbox / XInput) or **S-mode** (Switch). Many controllers have a switch or a button combination to choose
  the mode, and their buttons change in each one. If PadsWay knows the controller, it comes already
  selected; check that it matches the mode yours is in.

When you press **Continue**, two questions may come up:

- **The controller is already paired.** Pairing it again **replaces its whole configuration**: you lose its
  [Mapper](#mapper) and [Calibration](#calibration-panel) settings (triggers, touchpad...). Game profiles
  don't change. If it shares that configuration with other connections, you can **Remap controllers** (it
  changes for all of them) or **Split this controller** (this one is paired separately and the other
  connections stay as they were).
- **Is it another connection of a controller you already have?** If there are controllers paired with the
  same layout and the same mode, PadsWay asks whether this is one of them: for example, the same controller
  over Bluetooth after pairing it over USB. If there are several, you choose from a list. **Use that
  mapping** joins it to the chosen controller, with all its configuration, and ends there, without going
  through the buttons. **Map as new** continues with the wizard.

If the layout has elements with a state PadsWay doesn't know how to pair, it tells you how many there are
before starting: you can continue, and those elements are left unassigned.

### 3. Press each button

The wizard goes element by element, **in the order they have in the layout**: the one in the **Elements**
list of the [editor](#adding-and-removing-elements), that is, the order in which they were added. The stick
axes always come last. The editor doesn't let you reorder the list: if you want another order, think about
it when you create the layout. On the right, **Step *n* / *total*** and, in yellow, what you have to do; on
the drawing, the element in question lights up. Each one completes by itself when it is detected, and the
button number the controller sent appears on the drawing.

- **Buttons**: press the one that lights up.
- **D-pad**: press any direction.
- **Triggers**: squeeze them all the way.
- **Sticks**: push the stick all the way in the direction you are asked for (right, and then down) and
  release it before the next step. The sticks come last, after all the buttons. If one goes the wrong way
  afterwards, there is no need to repeat the wizard: check **Invert** on that axis in the [Calibration
  panel](#calibration-panel).
- **A D-pad that the controller sends as a stick** (e.g. the 8BitDo Zero 2): press down, and then right.

At the bottom, three buttons: **Back** undoes the last step so that you can repeat it, **Skip** leaves this
element unassigned (for example, a button your controller doesn't have) and **Cancel** leaves without
saving.

**Gyroscope and accelerometer.** If the layout has a gyroscope, the wizard calibrates it in its step. Each
phase starts when you press any button on the controller, so that you can get into position with both hands
on it; the resting phases are closed with **Done, next phase** or with any button on the controller. (The
wizard's help texts call that button **Continue**.)
1. **Still, face up**: the D-pad and the buttons facing the ceiling, without touching anything, for a few
   seconds.
2. **Face down**, still (only if the controller has an accelerometer).
3. **Three turns**, one per axis: tilting right and left; forward and backward; with the controller upright,
   facing you, turning it like a steering wheel to the right and to the left. In each one, take the
   controller to one side and hold it still, then to the other and hold it still again. There is nothing to
   press: the wizard detects by itself when you have arrived and when you are still, and repeats the turn
   (**Round**) until it is sure (**Confidence**).

If a controller reads an axis the wrong way round, the wizard detects it and corrects it by itself. If it
can't find the gyroscope, it says so in orange: **Done, next phase** skips this step, and **Back** returns
to the previous step; complete it again and the gyroscope starts from scratch. If a turn isn't clear after
several rounds, the step ends anyway, the result marks it in orange and the controller is saved without a
gyroscope. **Back**, in the middle of the gyroscope step, repeats the previous phase.

**Touchpad.** First it asks you to press its click, like one more button. Then, the surface (the first two
phases start, as with the gyroscope, when you press a button on the controller):
1. **Lift your finger** off the touchpad for a few moments.
2. **Tap 5 times**, each time at a clearly different point (for example along a diagonal, from one corner to
   the opposite one), releasing completely between taps. Below you can see how many taps it has counted.
3. **Slide your finger to the right edge**, several times, watching the number below; when it stops going
   up, press any button on the controller (the touchpad click doesn't count) or **Done, next phase**.
4. The same **towards the bottom edge**.

If it fails, **Done, next phase** skips the surface. **Back** returns to the previous phase or, if the first
one failed, to the touchpad click: press it and the surface starts again.

### 4. Result

A summary of what was paired: how many buttons and axes, the D-pad and, if there are any, the gyroscope and
the touchpad (in orange if they couldn't be calibrated). Below, the list button by button. Buttons marked
**(visual only)** have no equivalent on an Xbox controller (back paddles, mute button, touchpad click...):
they show on the drawing, but do nothing until you assign them something in the [Mapper](#mapper). The
touchpad click is the exception with the [DualShock 4
output](#gyroscope-accelerometer-and-touchpad-on-the-dualshock-4-output), which has one.

- **Save**: saves the pairing. The controller works with it right away, without restarting.
- **Repeat**: starts again from the first button (the name and the mode are kept).
- **Cancel**: leaves without saving.

What the wizard writes → [Technical reference](TECHNICAL.md#adding-a-new-controller--datacontrollersjson).
