# Install FRS-CE

This guide starts from a normal, unmodified calculator. Everything you need is free.

## What you need

- A **TI-84 Plus CE, CE-T or CE Python**, or a **TI-83 Premium CE**. Only the CE-T has been tested. The older TI-84 Plus, without a colour screen, will not work.
- The **USB cable** that came in the calculator's box. If yours is gone, use any mini-USB cable that carries data.
- A Windows or Mac computer with **[TI Connect CE](https://education.ti.com/en/products/computer-software/ti-connect-ce-sw)**, free from TI.

> **Do not update your calculator's OS.** Newer versions are harder to unlock, and you cannot go back. If TI Connect CE offers an update, say no.

> **Back up anything important first.** Installing or crashing can clear the calculator's RAM.

## 1. Find your OS version

On the calculator, press `2nd`, then `+`, then `1`. The number is on that screen, such as `5.8.0`.

## 2. Download the files

- The game, from the [latest release](https://github.com/SiriWastaken/FRS-CE/releases/latest): `FRSCEREBUILT.8xp`, `FRSCECRESCENDO.8xp`, or both.
- The [C libraries](https://github.com/CE-Programming/libraries/releases/latest): `clibs.8xg`. The games do not open without them.

## 3. Unlock the calculator

TI blocks programs like this one from OS 5.5 on. A free tool called [arTIfiCE](https://yvantt.github.io/arTIfiCE/) brings them back. Find your version:

### OS 5.4 or earlier

Nothing to do. Go to step 4.

### OS 5.5 to 5.8.4

1. Download `arTIfiCE_v2.1.8xp` from the [arTIfiCE page](https://yvantt.github.io/arTIfiCE/).
2. Send it to the calculator, as in step 4.

### OS 5.8.5

This one **resets the calculator's RAM**. Archive or back up what you want to keep.

1. Download the v3 zip from the [arTIfiCE page](https://yvantt.github.io/arTIfiCE/) and unzip it. You get `arTIfiCE.8xp` and `INEQUVAR.8xv`.
2. Press `apps` and check that **Inequalz** is there. If not, the arTIfiCE page links to it.
3. Reset the RAM: press `2nd`, `+`, `7`, `1`, and confirm.
4. Send **only** `arTIfiCE.8xp`, to RAM.
5. Open Inequalz from `apps`. Press a key to pass the first screen, and stay on the `Y=` screen.
6. Now send `INEQUVAR.8xv`. The calculator restarts by itself.
7. Press `apps` and open **AsmHook2** once.

If a step does not match what you see, follow the arTIfiCE page. It is kept up to date.

## 4. Send the files

1. Connect the calculator with the cable and turn it on.
2. Open TI Connect CE and go to **Calculator Explorer**.
3. Drag in `clibs.8xg` and the game, and press **Send**.

## 5. Play

| OS | How to start the game |
|---|---|
| 5.4 or earlier | Press `2nd`, `0` and pick `Asm(`. Then press `prgm`, pick `REBUILT`, and press `enter` |
| 5.5 to 5.8.4 | Press `prgm`, choose TI-Basic if asked, and run program `A`. Pick the game from the list |
| 5.8.5 | Press `prgm` and run `REBUILT` |

CRESCENDO is called `CRESCEND` on the calculator. The [keys are in the README](README.md#keys).

Leave with `clear`. Best scores are only saved when you exit.

## If something goes wrong

| Problem | Fix |
|---|---|
| The computer does not see the calculator | Turn it on, push the cable in firmly, and try another USB port. Some cables only charge |
| It complains about a missing library | Send `clibs.8xg` again |
| `RAM Free` flashes and the game does not open | The game needs about 55 KB of free RAM. Archive or delete other programs: `2nd`, `+`, `2` |
| On 5.8.5, the game stopped opening | The RAM was reset. Open AsmHook2 once from `apps` |
| It stopped opening after an exam | Exam mode removes arTIfiCE. Do step 3 again |
| The calculator froze | Press the reset button on the back |
