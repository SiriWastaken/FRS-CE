# ![FRS-CE: FRC robot games for the TI-84 Plus CE family](docs/text/title.png)

FRC robot games for the TI-84 Plus CE family, in C: a simplified, offline take on the [FRS Simulator](https://frsim.com). Unofficial.

**[Download the latest release](https://github.com/SiriWastaken/FRS-CE/releases/latest)** and follow the **[install guide](INSTALL.md)**. It is free, and starts from a calculator straight out of the box.

<!-- Video of a real calculator goes here -->

![All 23 robots playing a match of REBUILT side by side](docs/robots-rebuilt.gif)

All 23 of REBUILT's robots play a match on the same clock, each on its own route. It runs ahead between scenes, marked >>. An autopilot drives, so the scores say little about the real robots.

| Game | File | Name on the calculator | Robots |
|---|---|---|---|
| [REBUILT](games/rebuilt/README.md) (2026) | `FRSCEREBUILT.8xp` | `REBUILT` | 23 real ones |
| [CRESCENDO](games/crescendo/README.md) (2024) | `FRSCECRESCENDO.8xp` | `CRESCEND` | 4 real ones and 4 made-up examples |

Each game is one program, and they can be installed together. They are built for the whole family: TI-84 Plus CE, CE-T and Python editions, and TI-83 Premium CE. Only the CE-T has been tried. To make another game, start from the [template](games/template/README.md).

**Status: v0.11.** Single player: pick a robot, drive it through a full match, and beat its best score. There is no climbing and there are no penalties. Both games are confirmed working on a TI-84 Plus CE-T with OS 5.8.0 and arTIfiCE v2.1.

<a name="put-it-on-the-calculator"></a>

## ![Put it on the calculator](docs/text/install.png)

**[INSTALL.md](INSTALL.md) has every step.** In short:

1. Send the C libraries ([`clibs.8xg`](https://github.com/CE-Programming/libraries/releases/latest)) and a game from the [latest release](https://github.com/SiriWastaken/FRS-CE/releases/latest) with TI Connect CE.
2. On OS 5.5 or newer, unlock the calculator with [arTIfiCE](https://yvantt.github.io/arTIfiCE/): v2.1 up to OS 5.8.4, v3 for 5.8.5.
3. Run the game.

Games install to the archive; keep them there. Launching copies one into RAM, so about 55 KB of RAM must be free. Up to v0.9 there was one program, `FRSCE`; it is the same game as `REBUILT`, so delete it.

<a name="keys"></a>

## ![Keys](docs/text/keys.png)

| Key | In menus | On the field |
|---|---|---|
| Arrows | Move, change a setting | Drive. Directions are the screen's, whichever way the robot faces |
| 2nd / Mode | 2nd selects | Turn left / right |
| Alpha (held) | | REBUILT: shoot at your hub from your alliance zone, or pass fuel back to it from anywhere else. CRESCENDO: shoot at your speaker when in range, score when touching your amp, otherwise pass |
| Enter | Select | Start the match; play again at the end |
| X,T,θ,n | | REBUILT: raise or lower the hopper (498, 1678 and 5460). CRESCENDO: amplify, after 2 amp notes |
| Zoom | | Next zoom: 1x, 2x, 4x. At 2x and 4x the camera stands still, and jumps ahead when the robot nears an edge |
| Clear | Back; exits from the home screen | Back |

Robots with a turret aim whichever way they face. The others turn themselves while Alpha is held, unless you are turning with 2nd or Mode. There is no intake key: robots always take pieces in at the front, where the white arrow is.

2nd, Mode, Alpha and X,T,θ,n sit under the left thumb. They share no keypad column with the arrows, so using them while driving diagonally cannot cause ghost key presses.

<a name="robots"></a>

## ![Robots](docs/text/robots.png)

| ![REBUILT](docs/text/rebuilt.png) | ![CRESCENDO](docs/text/crescendo.png) |
|---|---|
| ![4414 collects fuel and scores it in REBUILT](docs/rebuilt.gif) | ![254 collects and shoots notes in CRESCENDO](docs/crescendo.gif) |

In REBUILT, 498, 1678 and 5460 turn gold when they raise their hopper to hold more. CRESCENDO's four real robots are below: 254 and 1678 on top, 7558 and 5940 under them.

![Four robots playing AUTO in CRESCENDO side by side](docs/robots-crescendo.gif)

The GIF of all 23 robots was recorded from the game's code compiled for a computer, and the others from the real programs running in a simulated calculator, with a script pressing the keys. They are not videos of a real calculator, and a real one may run at a different speed.

<a name="build"></a>

## ![Build](docs/text/build.png)

Needs the [CE C/C++ Toolchain](https://github.com/CE-Programming/toolchain/releases) v15.0, installed here at `~/CEdev`.

```sh
export PATH=~/CEdev/bin:$PATH
make -j                   # every game, into bin/
make GAME=crescendo       # one game
make -j check             # all tests, run on the computer
```

The linker may warn about `.note.GNU-stack`. That comes from the toolchain's own files and is harmless here.

<a name="structure"></a>

## ![Structure](docs/text/structure.png)

| Folder | File | Job |
|---|---|---|
| `src/app` | `main.c`, `menu.c`, `input.c`, `settings.c` | Main loop, screens, keypad, and the alliance saved in the AppVar `FRSCECFG`, which all games share |
| | `save_score.c` | Saves each robot's best score in an archived AppVar, one per game |
| | `game.h` | The words each game provides |
| `src/engine` | `drive.c`, `collide.c` | Swerve, mecanum, H-drive and tank driving, and being stopped by structures and walls |
| | `loose.c` | Game pieces that are tracked one by one |
| | `periods.c` | The match clock |
| | `aim.c`, `trig.c`, `random.c`, `units.h` | Aiming, integer sine and cosine, random numbers, field units |
| | `view.c` | Camera: zoom, following, field-to-screen conversion |
| | `scores.c` | Best scores: finding a robot's entry, spotting a record |
| | `timing.c` | Measures the parts of a frame for the Timings screen |
| `src/draw` | `draw.c`, `render.c` | Palette, drawing helpers, and the menu screens |
| | `render_field.c` | The field screen: decides what has to be repainted |
| | `render_background.c`, `render_robot.c`, `render_bars.c` | Its parts |
| | `render_loose.c` | Draws the pieces of `loose.c` |
| | `render_parts.h` | What each game's drawing code provides |
| `games/<name>` | | One game: field, rules, robots, pieces, words and tests. [What each file is for](games/template/README.md) |
| `tests` | | Tests every game has to pass. `tests/host` stands in for the calculator's graphics library |

Rules and physics use no calculator headers, so they are tested on a computer. [What the engine does for a game, and what it does not](docs/ENGINE.md).

<a name="memory-and-hardware"></a>

## ![Memory and hardware](docs/text/memory.png)

- The eZ80 has no floating-point unit, so everything is done in integers.
- All of the game's data has to fit in about 60 KB.
- Only what changed since the last frame is repainted. That is what makes 16 to 24 frames a second possible.

Sizes, frame rates and a compiler bug are in the [technical notes](docs/TECHNICAL.md).

<a name="limitations"></a>

## ![Limitations](docs/text/limitations.png)

- It is a program (`.8xp`), not a TI Flash App, so it needs a launcher on newer OS versions.
- It does not power off when idle. Exit when you are done.
- The alliance setting is kept in RAM, so a RAM reset clears it. Best scores are archived and survive one.
- Best scores are saved when you exit, so a crash loses the ones from that session.
- No climbing, penalties or ranking points.
- The frame rate is shown at the bottom right, up to 16 in REBUILT and 24 in CRESCENDO, which has fewer pieces to move. v0.10, which stopped at 16 in both, showed 16 at both 2x and 4x on a TI-84 Plus CE-T.
- Single player, with no other robots.
- Not reproduced: the 3D robot, the Mona Sans font, transparency, multiplayer, ranked, leaderboards, accounts, replays, the seasonal theme and sponsor branding.

<a name="license"></a>

## ![License](docs/text/license.png)

[MIT](LICENSE). FIRST, FRC, REBUILT and CRESCENDO are trademarks of FIRST, which has no part in this project.
