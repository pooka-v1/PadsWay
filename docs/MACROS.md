# PadsWay — Macro syntax

[Leer en español](MACROS.es.md)

A **macro** is a sequence of button presses and stick movements that PadsWay performs for you when you
press a single button: a fighting game combo, rapid fire, a cheat code.

Each macro is stored as a line of text. For example, `CD, CR + X` means "D-pad down and then D-pad right and
X at the same time". PadsWay reads that text from left to right and turns it into a list of steps, each with
its buttons and its duration. When you launch the macro, it runs them in order on the virtual controller,
and the game receives them as if you were pressing them yourself.

This document explains how to write that text: the buttons and the sticks, how to combine and repeat them,
how long each step lasts, and what happens if you press something while the macro is running. At the end
there are examples to copy.

**You don't need to know any of this to create macros**: the visual editor writes the text for you. See
[Macro library](MANUAL.md#macro-library) in the manual. It will help you write macros by hand, tweak them,
or understand someone else's.

The text goes in the **DSL** field of the macro editor. DSL stands for *Domain-Specific Language*: a small
language made for a single purpose. PadsWay's is only for writing macros. Below the field there is a
collapsible cheat sheet, **DSL Reference**. Where macros are stored and how they are assigned in the JSON
files → [technical reference](TECHNICAL.md#macro-action--from-the-library-or-written-in-the-button).

Upper and lower case are the same, and spaces don't count: `cd=80,cl+y` is the same as `CD=80, CL + Y`.

---

## Buttons

`A`, `B`, `X` and `Y` are always the buttons of an Xbox controller. With the DualShock 4 output they are
translated by position: A is Cross, B is Circle, X is Square and Y is Triangle.

The names are short so that a long macro fits on one line. Almost all of them are initials: `L` is *Left*,
`R` *Right*, `U` *Up*, `D` *Down* and `C` *Cross* (the D-pad).

| Name | Button | Where it comes from |
|---|---|---|
| `A` `B` `X` `Y` | A, B, X, Y | The letter on the button itself |
| `L1` `R1` | LB, RB | *Left* / *Right* 1, as on PlayStation |
| `L2` `R2` | LT, RT triggers, always fully pressed | *Left* / *Right* 2, as on PlayStation |
| `L3` `R3` | Stick clicks | *Left* / *Right* 3, as on PlayStation |
| `ST` | Start | The first two letters of *Start* |
| `SE` | Select (Back) | The first two letters of *Select* |
| `CU` | D-pad up | *Cross Up* |
| `CD` | D-pad down | *Cross Down* |
| `CL` | D-pad left | *Cross Left* |
| `CR` | D-pad right | *Cross Right* |
| `CUR` | D-pad up-right | *Cross Up Right* |
| `CUL` | D-pad up-left | *Cross Up Left* |
| `CDR` | D-pad down-right | *Cross Down Right* |
| `CDL` | D-pad down-left | *Cross Down Left* |

The Home button and the touchpad click can't be used in macros. `HO` (Home) is accepted, but does nothing.

## Sticks

The name of the axis followed by its value, from `-1` to `1`: `LAX0.5`, `RAY-1`.

The first letter is the stick, left (`L`) or right (`R`); the `A` stands for *Analog*, and the last letter is
the axis: `X` horizontal, `Y` vertical.

| Name | Axis | -1 | 1 | Where it comes from |
|---|---|---|---|---|
| `LAX` | Left stick, horizontal | Left | Right | *Left Analog X* |
| `LAY` | Left stick, vertical | Down | Up | *Left Analog Y* |
| `RAX` | Right stick, horizontal | Left | Right | *Right Analog X* |
| `RAY` | Right stick, vertical | Down | Up | *Right Analog Y* |

- Decimals use a point and need a digit before it: `0.5`, not `.5`. Positive values have no sign: `LAX+0.5`
  is an error.
- **Diagonals**: use `0.71` on each axis, not `0.5`. With `0.5` the direction is the same, but the stick only
  reaches 70% of its travel.

---

## Combining

| You write | What it does |
|---|---|
| `A, B, C` | Sequence: A, then B, then C. Each step starts 200 ms after the previous one |
| `A + Y` | A and Y at the same time |
| `B=1000` | Holds B for 1000 ms |
| `A + Y=1000` | Holds A and Y for 1000 ms |
| `A, 500, B` | A number on its own is a pause: here, 500 ms more before B |

## Repeating

| You write | What it does |
|---|---|
| `A*5000` | Repeats A for 5000 ms, once every 200 ms |
| `A*1000/10` | Repeats A 10 times in 1000 ms |
| `A*UP` | Repeats A while you hold down the button that launches the macro |
| `A*DO` | Starts when you press and stops when you press again |
| `(A, B)*5000` | Repeats the whole sequence. Works with all four forms |

- **`UP` and `DO` come from what the button does**: *Up* is releasing it and *Down* is pressing it. `*UP`
  repeats until you release it; `*DO`, until you press it again, so you can let go and the macro keeps
  running on its own.
- **The number is the time, not the count.** `(A, B)*1` doesn't run it once: it cuts it off after 1 ms. To run
  it just once, don't add a repeat.
- If the time runs out halfway through the sequence, the macro is cut off there.
- **Pressing again stops the macro.** That includes macros with a fixed duration: if it is still running, the
  second press stops it instead of starting it over. With `*UP` it stops when you release.

### Repeating only a part

The `*` repeats only the step right before it. To repeat several steps, put them in parentheses:

| You write | What it does |
|---|---|
| `A, B*3000` | Presses A once and then repeats B for 3 seconds |
| `A*3000, B` | Repeats A for 3 seconds and then presses B once |
| `A, B + X*3000` | Presses A once and then repeats B + X, both at the same time |
| `A, (B, X)*3000, Y` | Presses A, repeats the sequence B, X for 3 seconds and ends with Y |

`*UP` and `*DO` only work on the whole macro: `A*UP` or `(A, B)*UP`. On a part of it, as in `A, B*UP`, they
are an error.

If there is leftover text that makes no sense, as in `A B` (the comma is missing), the editor shows an error
and tells you its position.

---

## Timing

Unless you say otherwise, each step holds the button for **80 ms** and lasts **200 ms** in total: for the
other 120 ms the button is released. With `=`, the button is held for the whole step: `A=80` presses it for
80 ms and moves on to the next step with no gap.

| | Held | Step duration | Good for |
|---|---|---|---|
| `A` | 80 ms | 200 ms | Menus, codes, mashing a button |
| `A=80` | 80 ms | 80 ms | Fast movements, holding something without interruptions |

**Holding something without interruptions.** In a repeat, the gap shows: the button is released and pressed
again on every cycle. That is what you want for mashing a button, but not for running or aiming. With `=`
there is no gap.

An example: in *Final Fantasy VII* you want to walk and run with the left stick, depending on how far you push
it. Walking needs no macro: the stick is enough. To run you also have to hold the run button, so you create
one macro for each direction. The button has to be held all the time, or the character will run in fits and
starts. This is the one for the right:

```
(LAX1 + A=200)*UP
```

It holds the stick to the right and A, without interruptions, until you release the stick. In the other three
only the direction changes: `LAX-1` left, `LAY1` up and `LAY-1` down.

To use them, split each direction of the stick into two [ranges](MANUAL.md#ranges) in the Mapper or in the
game's profile: in the first half of the travel, the stick itself (walk); in the second, the macro (run).

**Steps that are too short.** Most games read the controller once per frame, every 16 ms at 60 fps: a shorter
step can be missed. For a direction, 30-40 ms is usually enough; for a button, about 80 ms. If a macro fails
now and then, try making the steps longer.

---

## What happens to what you press yourself

While a macro is running, your controller keeps working and adds to it. There are two special cases:

- **D-pad**: while a step is pressing a D-pad direction, yours doesn't count. If you are moving right and the
  macro sends down, the game receives down, not the diagonal. In steps without the D-pad, yours works.
- **Sticks**: in the direction the macro pushes, whichever of the two pushes further wins; in the opposite
  direction, the macro wins. On an axis the macro leaves at `0`, your stick is in charge: `LAX0` doesn't
  center it.

---

## Examples

All of them can be copied as they are into the DSL field. If an example has several macros, there is one per
line: create each one separately.

**Two buttons at once** (Soul Calibur grabs, awkward on a PlayStation controller)
```
A + Y
```

**Rapid fire** while you hold the button, and exactly 10 presses in one second
```
A*UP
A*1000/10
```

**Hadouken** (fighting games), facing right and facing left
```
CD=30, CDR=50, CR + X=80
CD=30, CDL=50, CL + X=80
```
`CDR` is the diagonal: down and right at the same time. It is not the same as `CD, CR`, which is two steps in
a row.

**Shoryuken**, facing right and facing left
```
CR=30, CD=50, CDR + L1=80
CL=30, CD=50, CDL + L1=80
```

**Konami Code**
```
CU, CU, CD, CD, CL, CR, CL, CR, B, A, ST
```

**Running with the stick** (*Final Fantasy VII*): four macros, one per direction (right, left, up and down).
How to set them up is in [Timing](#timing)
```
(LAX1 + A=200)*UP
(LAX-1 + A=200)*UP
(LAY1 + A=200)*UP
(LAY-1 + A=200)*UP
```
If your game uses another button to run, change the `A` to that one.

**Auron's Overdrive** (*Final Fantasy X*, Banishing Blade)
```
CU, L1, CD, R1, CR, CL, Y
```

**Lulu's Overdrive** (*Final Fantasy X*): presses A, waits for it to start and spins the right stick for 7
seconds, about four turns per second
```
A, 1500, (RAX0+RAY1=30, RAX0.71+RAY0.71=30, RAX1+RAY0=30, RAX0.71+RAY-0.71=30,
RAX0+RAY-1=30, RAX-0.71+RAY-0.71=30, RAX-1+RAY0=30, RAX-0.71+RAY0.71=30)*7000
```
The 8 steps of the spin are the ones added by the editor's **Spin CW** shortcut. With more intermediate
points, written by hand, the spin is smoother: with 16 points of 17 ms the game got to count 10 turns; by
hand, the maximum is around 6.
