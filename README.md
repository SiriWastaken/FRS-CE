# ![FRS-CE: FRC robot games for the TI-84 Plus CE family](docs/text/title.png)

FRC robot games for the TI-84 Plus CE family, in C: a simplified, offline take on the [FRS Simulator](https://frsim.com). Unofficial.

| Game | File | Name on the calculator | Robots |
|---|---|---|---|
| [REBUILT](games/rebuilt/README.md) (2026) | `FRSCEREBUILT.8xp` | `REBUILT` | 23 real ones |
| [CRESCENDO](games/crescendo/README.md) (2024) | `FRSCECRESCENDO.8xp` | `CRESCEND` | 4 real ones and 4 made-up examples |

Each game is one program, and they can be installed together. They are built for the whole family: TI-84 Plus CE, CE-T and Python editions, and TI-83 Premium CE. Only the CE-T has been tried. To make another game, start from the [template](games/template/README.md).

**Status: v0.10.** Single player: pick a robot and drive it through a full match. There is no climbing and there are no penalties. Both games are confirmed working on a TI-84 Plus CE-T with OS 5.8.0 and arTIfiCE v2.1.

| ![REBUILT](docs/text/rebuilt.png) | ![CRESCENDO](docs/text/crescendo.png) |
|---|---|
| ![4414 collects fuel and scores it in REBUILT](docs/rebuilt.gif) | ![254 collects and shoots notes in CRESCENDO](docs/crescendo.gif) |

<a name="robots"></a>

## ![Robots](docs/text/robots.png)

Six of REBUILT's 23 robots drive the same route through AUTO: 2910, 1690 and 1678 on top, 254, 118 and 2481 below. 1678 turns gold when it raises its hopper to hold more.

![Six robots playing AUTO in REBUILT side by side](docs/robots-rebuilt.gif)

CRESCENDO's four real robots: 254 and 1678 on top, 7558 and 5940 below.

![Four robots playing AUTO in CRESCENDO side by side](docs/robots-crescendo.gif)

These GIFs were recorded from the real programs running in a simulated calculator on a computer, with a script pressing the keys. They are not videos of a real calculator, and a real one may run at a different speed.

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

<a name="put-it-on-the-calculator"></a>

## ![Put it on the calculator](docs/text/install.png)

1. Check the OS version: `2nd`, `+`, `1`.
2. In TI Connect CE, send the C libraries ([`clibs.8xg`](https://github.com/CE-Programming/libraries/releases/latest)) and the games you want, from the [latest release](https://github.com/SiriWastaken/FRS-CE/releases/latest) or from `bin/`. Up to v0.9 there was one program, `FRSCE`; it is the same game as `REBUILT`, so delete it.
   The program needs GRAPHX 14, KEYPADC 2 and FILEIOC 8 or newer.
   Games install to the archive. Keep them there: launching copies one into RAM, so about 50 KB of RAM must be free (up to 38 KB for the program, the rest for the C libraries). If Cesium flashes `RAM Free` and goes back to its list, there is not enough; archive or delete other programs.
3. Launch one. It opens on its home screen.

| OS | How to launch |
|---|---|
| 5.4 or earlier | From the `prgm` menu: `Asm(prgmREBUILT)`. `Asm(` is in the catalog (`2nd`, `0`) |
| 5.5 to 5.8.4 | [arTIfiCE](https://yvantt.github.io/arTIfiCE/) v2.1: `prgm`, TI-Basic if asked, run program `A`, pick the game |
| 5.8.5 | arTIfiCE **v3**; v2.1 does not work. Its install resets RAM, so follow [its steps](https://yvantt.github.io/arTIfiCE/) first and do step 2 after. Then open AsmHook2 once from `apps` and run the game from `prgm` |

Back up anything important in RAM first. A crash in any native program can clear RAM.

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

<a name="structure"></a>

## ![Structure](docs/text/structure.png)

| Folder | File | Job |
|---|---|---|
| `src/app` | `main.c`, `menu.c`, `input.c`, `settings.c` | Main loop, screens, keypad, and the alliance saved in the AppVar `FRSCECFG`, which all games share |
| | `game.h` | The words each game provides |
| `src/engine` | `drive.c`, `collide.c` | Swerve driving, and being stopped by structures and walls |
| | `aim.c`, `trig.c`, `units.h` | Aiming, integer sine and cosine, field units |
| | `view.c` | Camera: zoom, following, field-to-screen conversion |
| | `timing.c` | Measures the parts of a frame for the Timings screen |
| `src/draw` | `draw.c`, `render.c` | Palette, drawing helpers, and the menu screens |
| | `render_field.c` | The field screen: decides what has to be repainted |
| | `render_background.c`, `render_robot.c`, `render_bars.c` | Its parts |
| | `render_parts.h` | What each game's drawing code provides |
| `games/<name>` | | One game: field, rules, robots, pieces, words and tests. [What each file is for](games/template/README.md) |
| `tests` | | Tests every game has to pass. `tests/host` stands in for the calculator's graphics library |

Rules and physics use no calculator headers, so they are tested on a computer.

<a name="memory-and-hardware"></a>

## ![Memory and hardware](docs/text/memory.png)

| Item | Bytes | Source |
|---|---|---|
| `FRSCEREBUILT.8xp` | 38,137, and 32,732 of static variables | build output, `z80-none-elf-size` |
| `FRSCECRESCENDO.8xp` | 34,991, and 28,716 of static variables | the same |
| Saved robot picture, in the static variables | 24,027 | the same |
| Room for static data and heap | 60,690 | toolchain defaults, `BSSHEAP_LOW`/`HIGH` |
| Two 320x240 8-bit buffers | 153,600 | all of video memory |

- The calculator has 256 KB of RAM, but a program does not get all of it. The 60,690-byte region is the budget for simulation state.
- No dynamic allocation in this code.
- The eZ80 has no floating-point unit, so the code uses integers only. The screen is redrawn only when something changes.
- At every zoom only what changed since the last frame is repainted, until the camera jumps. Counted on a computer for REBUILT, the pixels written per frame while driving went from v0.8's 7,100 to 4,300 at 1x, 88,000 to 15,000 at 2x and 88,000 to 48,000 at 4x. An eZ80 interpreter running the real program and graphx puts REBUILT at about 15 frames a second while driving, at every zoom, against 9, 7 and 6 for v0.7. The limit is 16. CRESCENDO gets 14 to 16, the least with every note on the carpet at 4x. The calculator itself has not been timed yet.
- A picture of the robot is saved while it is not turning. For drawing, its direction is rounded to 1/128 of a turn.
- Everything is compiled with `-Oz`. At `-O1` and `-O2` this compiler loses the stack in `render_field_begin`, and the program crashes as it opens. A program can be about 64 KB at most.
- 256 palette colours at 5 bits per channel. The original's dark panel colours merge into the background at that depth, so they are lightened.

<a name="limitations"></a>

## ![Limitations](docs/text/limitations.png)

- It is a program (`.8xp`), not a TI Flash App, so it needs a launcher on newer OS versions.
- It does not power off when idle. Exit when you are done.
- The alliance setting is kept in RAM, so a RAM reset clears it.
- No climbing, penalties or ranking points.
- The frame rate is shown at the bottom right, up to 16. v0.10 showed 16 at both 2x and 4x on a TI-84 Plus CE-T.
- Single player, with no other robots.
- Not reproduced: the 3D robot, the Mona Sans font, transparency, multiplayer, ranked, leaderboards, accounts, replays, the seasonal theme and sponsor branding.

<a name="license"></a>

## ![License](docs/text/license.png)

[MIT](LICENSE). FIRST, FRC, REBUILT and CRESCENDO are trademarks of FIRST, which has no part in this project.
