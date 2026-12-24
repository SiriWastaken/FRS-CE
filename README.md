# FRS-CE

A native C take on the [FRS Simulator](https://frsim.com) for the TI-84 Plus CE family, targeting the 2026 FRC game REBUILT. Runs offline on the calculator. Unofficial.

**Status: v0.5, single player.** You drive one robot through a full match. Tower climbing and penalties are missing. Confirmed working on a TI-84 Plus CE-T with OS 5.8.0 and arTIfiCE v2.1.

![Layout preview](docs/preview.png)

The picture is a computer-side preview: the real drawing code run through a stand-in for graphx. It is not a calculator screenshot. Its fps figure is a placeholder.

## Build

Needs the [CE C/C++ Toolchain](https://github.com/CE-Programming/toolchain/releases) v15.0, installed here at `~/CEdev`.

```sh
export PATH=~/CEdev/bin:$PATH
make              # bin/FRS-CE.8xp
make NAME=FRSCE   # same program, plain name (see below)
make check        # menu, field, camera, physics, fuel and match tests, run on the computer
```

The linker may warn about `.note.GNU-stack`. That comes from the toolchain's own files and is harmless here.

## Put it on the calculator

1. Check the OS version: `2nd`, `+`, `1`.
2. In TI Connect CE, send the C libraries ([`clibs.8xg`](https://github.com/CE-Programming/libraries/releases/latest)) and `FRSCE.8xp`, from the [latest release](https://github.com/SiriWastaken/FRS-CE/releases/latest) or built with `make NAME=FRSCE`.
   The program needs GRAPHX 14, KEYPADC 2 and FILEIOC 8 or newer.
   The default `FRS-CE.8xp` is the same program, but the hyphen may stop it launching anywhere except a shell.
3. Launch it. FRS-CE opens on its home screen.

| OS | How to launch |
|---|---|
| 5.4 or earlier | From the `prgm` menu: `Asm(prgmFRSCE)`. `Asm(` is in the catalog (`2nd`, `0`) |
| 5.5 to 5.8.4 | [arTIfiCE](https://yvantt.github.io/arTIfiCE/) v2.1: `prgm`, TI-Basic if asked, run program `A`, pick `FRSCE` |
| 5.8.5 | arTIfiCE **v3**; v2.1 does not work. Its install resets RAM, so follow [its steps](https://yvantt.github.io/arTIfiCE/) first and do step 2 after. Then open AsmHook2 once from `apps` and run `FRSCE` from `prgm` |

Back up anything important in RAM first. A crash in any native program can clear RAM.

## Keys

| Key | In menus | On the field |
|---|---|---|
| Arrows | Move, change a setting | Drive. Directions are the screen's, whichever way the robot faces |
| 2nd / Mode | 2nd selects | Turn left / right |
| Alpha (held) | | Shoot at your hub from your alliance zone; pass fuel back to the zone from anywhere else |
| Enter | Select | Start the match; play again at the end |
| Zoom | | Next zoom: 1x, 2x, 4x. The camera follows the robot |
| Clear | Back; exits from the home screen | Back |

The turret aims by itself, whichever way the robot faces and while it moves. There is no intake key: the robot always takes in fuel at the front, where the white arrow is.

2nd, Mode and Alpha sit under the left thumb. They share no keypad column with the arrows, so using them while driving diagonally cannot cause ghost key presses.

## Device checklist

1. PLAY REBUILT shows the key list and one robot on the alliance chosen in Settings. Enter starts the match.
2. You drive straight away, in AUTO.
3. **AUTO lasts 20 seconds by a real clock**, and the whole match 2:46.
4. At 0:00 the robot stops for 3 seconds, then the timer shows 2:20 and you drive again.
5. The arrow side picks fuel up, to 115. The other sides push it.
6. Alpha in your zone scores without turning the robot, also while driving.
7. Alpha in the neutral zone passes fuel back into your zone.
8. From 2:10 one hub is dark and has no gold bar under its score.
9. Note the fps figure at the bottom right at 1x, 2x and 4x, with lots of fuel in view.
10. At the end your score is shown, and Enter plays again.

## Structure

| File | Job |
|---|---|
| `src/main.c` | Start-up, main loop, exit |
| `src/menu.c` | Screens, selection, settings state. No calculator headers |
| `src/input.c` | Keypad to actions, one per press |
| `src/field.c` | REBUILT geometry in field units. No calculator headers |
| `src/match.c` | Match clock, hub shifts, score. No calculator headers |
| `src/fuel.c` | Loose, rolling and flying fuel; intake contact; hub exits. No calculator headers |
| `src/sim.c` | The robot: swerve driving, collisions, intake, shooting and passing. No calculator headers |
| `src/collide.c` | Rotated-rectangle overlap test. No calculator headers |
| `src/trig.c` | Integer sine and cosine. No calculator headers |
| `src/view.c` | Camera: zoom, follow, field-to-screen conversion. No calculator headers |
| `src/render.c` | Home, settings and about screens |
| `src/render_field.c` | Draws the field, robot, fuel and scoreboard through `view.c` |
| `src/draw.c` | Palette and shared drawing helpers |
| `src/settings.c` | Saves the alliance in the AppVar `FRSCECFG` |
| `tests/` | Host tests for every module without calculator headers |

## Field

Blue is on the left, and the scoring table is along the bottom. Positions use the WPILib frame in units of 1/8 inch. Only the blue half is stored; red is the same half turned 180 degrees.

| Element | Size used (in) | Source |
|---|---|---|
| Field | 651.22 x 317.69 | field drawings, welded perimeter |
| Alliance zone, with start line | 158.6 deep | manual 5.3 |
| HUB | 47 x 47, centre 182.11 from the wall, 41.7 hexagonal opening | manual 5.4, drawings |
| BUMP | 73.0 x 44.4 | manual 5.5 |
| TRENCH | 50.34 opening, 12 base, 47 deep | manual 5.6, drawings |
| DEPOT | 42 x 27, 3 in barriers, open to the wall | manual 5.7, drawings |
| TOWER | 39 x 45.18 base, uprights 32.25 apart, 47 rungs | manual 5.8 |
| OUTPOST | 32 opening | manual 5.9.2 |

Sources: the [2026 game manual](https://firstfrc.blob.core.windows.net/frc2026/Manual/HTML/2026GameManual.htm), and drawing values taken from notes in a separate field model. `make check` compares the hub, tower and outpost positions with WPILib's 2026 AprilTag layout.

- The manual gives the neutral zone as 283 in deep. The hub positions in the drawings leave 240 in between the hubs, trenches and bumps on each side, and that is what is drawn.
- The tower base is drawn from the wall outward, as the manual describes. That field model starts it 5.13 in out.
- The trench arm is drawn 4 in thick on both sides. On the real field the scoring-table side is 6 in.
- The hub nets, hub exits and AprilTags are not drawn.

## Match and scoring

| Period | Length | Hubs |
|---|---|---|
| AUTO | 20 s | both active |
| Pause, robot disabled | 3 s | fuel still counts for AUTO |
| Transition shift | 10 s | both active |
| Shifts 1 to 4 | 25 s each | one active, alternating. The alliance that scored more in AUTO is inactive first; a tie is random |
| End game | 30 s | both active |
| After the buzzer, robot disabled | 3 s | fuel still counts |

- From manual 6.4 and 6.5: one point per fuel in an active hub, nothing in an inactive one, and 3 seconds of grace after a hub turns off.
- 504 fuel, as in manual 6.3.4: 8 in the robot, 24 in each depot and outpost, 400 in the neutral zone. Scored fuel rolls back out into the neutral zone.
- Rule G407 is enforced: outside its alliance zone the robot cannot shoot at its hub, so it passes instead. The net behind each hub stops fuel that comes from the neutral zone side.
- With no opponent, scoring in AUTO always turns your own hub off first, in shifts 1 and 3.
- The player drives in AUTO, unlike a real match. Crossing the centre line then (rule G403) is not penalised.
- Fuel does not collide with other fuel, so pushed fuel can stack up. Fuel in the air passes over everything.

## Robot and physics

| Figure | Value | Source |
|---|---|---|
| Top speed | 14.1 ft/s | Team 4414 spec supplied by the user |
| Acceleration | 26 ft/s2 | same |
| Fire rate | 14 a second | same |
| Intake rate | 50 a second | same |
| Capacity | 115 fuel | same |
| Shooting on the move | 90% go in | same; read as accuracy while driving |
| Pass range | 31 ft | same ("feeds") |
| Turning | one turn a second | chosen here |
| Speed on bumps | 60% | chosen here |
| Shot speed | 300 in/s | chosen here |

- The spec's 142 lb of push is unused, because there is nothing to push.
- Shots from a standstill always go in. The turret turns instantly.
- The robot is a 34 in square: a 27 in frame plus bumpers. That is an assumption, not Team 4414's size. It starts on its starting line, in front of a bump.
- Physics runs at a fixed 32 steps a second, separate from drawing. If a frame takes longer than 4 steps, the robot slows down but the match clock keeps real time.
- Collisions use a separating axis test, without bounce or spin. The robot fits under the trench arm, and depot barriers do not slow it.

## Memory and hardware

| Item | Bytes | Source |
|---|---|---|
| `FRS-CE.8xp` | 20,050 | build output |
| Code and constants | 19,970 | `z80-none-elf-size` |
| Static variables | 7,879, mostly the fuel | `z80-none-elf-size` |
| Room for static data and heap | 60,690 | toolchain defaults, `BSSHEAP_LOW`/`HIGH` |
| Two 320x240 8-bit buffers | 153,600 | all of video memory |

- The calculator has 256 KB of RAM, but a program does not get all of it. The 60,690-byte region is the budget for simulation state.
- No dynamic allocation in this code.
- The eZ80 has no floating-point unit, so the code uses integers only. The screen is redrawn only when something changes.
- 256 palette colours at 5 bits per channel. The original's dark panel colours merge into the background at that depth, so they are lightened.

## Limitations

- It is a program (`.8xp`), not a TI Flash App, so it needs a launcher on newer OS versions.
- It does not power off when idle. Exit when you are done.
- The alliance setting is kept in RAM, so a RAM reset clears it.
- No tower climbing, penalties or ranking points yet.
- The frame rate has not been measured yet. The game shows it at the bottom right.
- Single player, with no other robots.
- Not reproduced: the 3D robot, the Mona Sans font, transparency, multiplayer, ranked, leaderboards, accounts, replays, the seasonal theme and sponsor branding.
