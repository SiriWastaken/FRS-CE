# FRS-CE

A native C take on the [FRS Simulator](https://frsim.com) for the TI-84 Plus CE family, targeting the 2026 FRC game REBUILT. Runs offline on the calculator. Unofficial.

**Status: v0.9, single player.** Pick one of 23 robots and drive it through a full match. Tower climbing and penalties are missing. v0.6 was confirmed working on a TI-84 Plus CE-T with OS 5.8.0 and arTIfiCE v2.1; v0.7 to v0.9 pass their tests on a computer and have **not yet been run on the calculator**.

![Layout preview](docs/preview.png)

The picture is a computer-side preview: the real drawing code run through a stand-in for graphx. It is not a calculator screenshot. Its fps figure is a placeholder.

## Build

Needs the [CE C/C++ Toolchain](https://github.com/CE-Programming/toolchain/releases) v15.0, installed here at `~/CEdev`.

```sh
export PATH=~/CEdev/bin:$PATH
make              # bin/FRS-CE.8xp
make NAME=FRSCE   # same program, plain name (see below)
make check        # menu, field, camera, physics, fuel, match, robot and drawing tests, run on the computer
```

The linker may warn about `.note.GNU-stack`. That comes from the toolchain's own files and is harmless here.

## Put it on the calculator

1. Check the OS version: `2nd`, `+`, `1`.
2. In TI Connect CE, send the C libraries ([`clibs.8xg`](https://github.com/CE-Programming/libraries/releases/latest)) and `FRSCE.8xp`, from the [latest release](https://github.com/SiriWastaken/FRS-CE/releases/latest) or built with `make NAME=FRSCE`.
   The program needs GRAPHX 14, KEYPADC 2 and FILEIOC 8 or newer.
   It installs to the archive. Keep it there: launching copies it into RAM, so about 50 KB of RAM must be free (38 KB for the program, the rest for the C libraries). If Cesium flashes `RAM Free` and goes back to its list, there is not enough; archive or delete other programs.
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
| X,T,θ,n | | Raise or lower the hopper (498, 1678 and 5460) |
| Zoom | | Next zoom: 1x, 2x, 4x. At 2x and 4x the camera stands still, and jumps ahead when the robot nears an edge |
| Clear | Back; exits from the home screen | Back |

Robots with a turret aim whichever way they face. The others turn themselves while Alpha is held, unless you are turning with 2nd or Mode. There is no intake key: robots always take in fuel at the front, where the white arrow is.

2nd, Mode, Alpha and X,T,θ,n sit under the left thumb. They share no keypad column with the arrows, so using them while driving diagonally cannot cause ghost key presses.

## Device checklist

1. PLAY REBUILT opens the robot list. Up and Down show each robot's stats, Enter picks it, and Enter again starts the match on the alliance chosen in Settings.
2. You drive straight away, in AUTO.
3. **AUTO lasts 20 seconds by a real clock**, and the whole match 2:46.
4. At 0:00 the robot stops for 3 seconds, then the timer shows 2:20 and you drive again.
5. The arrow side picks fuel up, to the robot's capacity. The other sides push it.
6. Alpha in your zone scores: 1690 (turret) without turning, 254 (no turret) by turning first.
7. Alpha in the neutral zone passes fuel back into your zone. 2481 is stopped by the trench but crosses the bumps; 254 fits under.
8. From 2:10 one hub is dark and has no gold bar under its score.
9. Drive around for about 20 seconds each at 1x, 2x and 4x. No trails, flicker or missing pieces should be left behind the robot or the fuel. Then press Clear twice, choose ABOUT and press Enter: the **Timings** screen shows the milliseconds each part of a frame takes at each zoom.
10. At the end your score is shown, and Enter plays again.

11. The team number is readable on the robot at every zoom.
12. With 1678, X,T,θ,n turns the robot gold and the limit goes from 50 to 85. It then hits the trench, and cannot lower the hopper until it holds 50 or less.

## Structure

| Folder | File | Job |
|---|---|---|
| `src/app` | `main.c` | Start-up, main loop, exit |
| | `menu.c` | Screens, selection, settings state |
| | `input.c` | Keypad to actions, one per press |
| | `settings.c` | Saves the alliance in the AppVar `FRSCECFG` |
| `src/engine` | `drive.c` | Swerve driving, and being stopped by structures and walls |
| | `collide.c` | Rotated-rectangle overlap test |
| | `trig.c` | Integer sine and cosine |
| | `view.c` | Camera: zoom, following, field-to-screen conversion |
| | `timing.c` | Measures the parts of a frame for the Timings screen |
| `src/rebuilt` | `field.c` | REBUILT geometry in field units |
| | `match.c` | Match clock, hub shifts, score |
| | `fuel.c` | Resting, rolling and flying fuel; intake contact; hub exits |
| | `robots.c` | Specs of the 23 robots |
| | `sim.c` | One step of the game: intake, shooting, passing, hopper |
| `src/draw` | `draw.c` | Palette and shared drawing helpers |
| | `render.c` | Home, robot select, settings, about and timings screens |
| | `render_field.c` | The field screen: decides what has to be repainted |
| | `render_background.c`, `render_fuel.c`, `render_robot.c`, `render_bars.c` | Its parts |
| `tests` | | Host tests. `tests/host` stands in for the calculator's graphics library |

`src/engine` and `src/rebuilt` use no calculator headers. The engine knows nothing about REBUILT except the field size and alliances in `field.h`, so another game would bring its own folder in place of `src/rebuilt`.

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
- Fuel at rest is stored and drawn as a count per 12 in square: one or two are drawn as balls, three or more as a full block. Fuel moves to the middle of its square when it stops. Counts and scores stay exact.
- Fuel does not collide with other fuel, so pushed fuel can stack up. Fuel in the air passes over everything.

## Robots

| Team | Robot | Speed ft/s | Accel ft/s2 | Push lb | Fire /s | Intake /s | Fuel | On move | Aims with | Pass ft | Size in | Trench |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 2910 Jack in the Bot | Re-Blitz | 16.7 | 29 | 130 | 32 | 50 | 55 | 0% | Chassis | 33 | 34 x 34 | Fits |
| 7558 ALT-F4 | Vanguard | 14.8 | 28 | 132 | 22 | 40 | 65 | 20% | Chassis | 30* | 34 x 34 | Fits |
| 1690 Orbit | KEPLER | 14.4 | 29 | 130 | 13 | 40 | 50 | 95% | Turret | 30* | 32 x 36 | Fits |
| 4414 HighTide | RIPCURRENT | 14.1 | 26 | 142 | 14 | 50 | 115 | 90% | Turret | 31 | 32 x 39 | Fits |
| 1114 Simbotics | Simbot Tim | 13.2 | 26 | 142 | 20 | 40 | 90 | 32% | Chassis | 30* | 30 x 36 | Too tall* |
| 7769 The CREW | CHUNK | 14.4 | 29 | 130 | 16 | 40 | 75 | 20% | Chassis | 30* | 32 x 36 | Fits* |
| 4946 The Alpha Dogs | MOTO MOTO | 14.4 | 29 | 130 | 15 | 30 | 100 | 46% | Turret | 30* | 38 x 40 | Too tall |
| 1678 Citrus Circuits | Limestone | 14.4 | 29 | 130 | 24 | 35 | 50-85 | 6% | Chassis* | 30* | 34 x 34 | Hopper down |
| 254 The Cheesy Poofs | Overload | 14.4 | 29 | 130 | 26 | 40 | 80 | 7% | Chassis | 30* | 32 x 36* | Fits |
| 118 Robonauts | Artemis | 14.4 | 29 | 130 | 11 | 24 | 50 | 75% | 2 turrets | 30* | 34 x 34* | Fits* |
| 2056 OP Robotics | Desperate Measures | 14.8 | 29 | 130 | 11 | 40 | 65 | 82% | Turret* | 30* | 33 x 37* | Fits* |
| 2481 Roboteers | Clyde | 14.1 | 24 | 152 | 20 | 40 | 115 | 0% | Chassis | 30* | 28 x 40 | Too tall* |
| 9999 West Coast Products | Competitive Concept | 14.4 | 34 | 109 | 10 | 18 | 45 | 0% | Chassis* | 30* | 34 x 34 | Fits* |
| 1833 Team BEAN | Clover | 14.4 | 25 | 150 | 18 | 30 | 65 | 45% | Chassis* | 30* | 31 x 37 | Fits* |
| 9496 LYNK | Matterhorn | 14.4 | 29 | 130 | 20 | 30 | 80 | 5% | Chassis | 30* | 34 x 34 | Fits |
| 9785 Alectrona | Lickitung | 16.1 | 34 | 109 | 18 | 40 | 65 | 6% | Chassis* | 30* | 34 x 34* | Fits* |
| 5460 Strike Zone | HELIOS | 14.4 | 29 | 127 | 18 | 45 | 45-75 | 50% | Chassis | 30* | 34 x 34* | Hopper down |
| 6329 The Bucks' Wrath | Roman II | 14.1 | 27 | 140 | 23 | 40 | 80 | 15% | Chassis | 30* | 31 x 37 | Fits |
| 6328 Mechanical Advantage | DARWIN | 14.1 | 28 | 131 | 16 | 35 | 80 | 49% | Chassis | 30* | 33 x 34 | Fits |
| 125 NUTRONs | FLUX | 15.1 | 29 | 127 | 12 | 35 | 70 | 70% | Turret | 30* | 34 x 36* | Fits |
| 359 Hawaiian Kids | Poi Pounder XXVII | 14.4 | 29 | 100 | 12 | 30 | 65 | 57% | Turret | 30* | 32 x 34 | Fits |
| 2046 Bear Metal | Bearricade Mk.II | 14.4 | 29 | 130 | 24 | 40 | 75 | 4% | Chassis | 30* | 34 x 34 | Fits |
| 498 The Cobra Commanders | Wild Weasel | 15.0 | 30 | 125 | 25 | 32 | 45-75 | 4% | Chassis | 30* | 34 x 34 | Hopper down |

The performance figures come from the robot pages on [FRS](https://frsim.com). Sizes are front to back by side to side, with bumpers. Anything marked * is an estimate, **not real team data**.

**Where sizes come from.** Most sources give the bare frame, so 3.5 in of bumper is added on each side.

| Team | Source |
|---|---|
| 359, 1690, 2046, 4946, 7769 | measured, with bumpers, in the team's public Onshape CAD, linked from its Chief Delphi release thread: [359](https://www.chiefdelphi.com/t/team-359-hawaiian-kids-2026-cad-release-q-a/521575), [1690](https://www.chiefdelphi.com/t/frc-orbit-1690-2026-robot-cad-release/520673), [2046](https://www.chiefdelphi.com/t/2046-cad-and-tech-binder-release-2026/523823), [4946](https://www.chiefdelphi.com/t/4946-the-alpha-dogs-2026-cad-and-documentation-release/521568), [7769](https://www.chiefdelphi.com/t/frc-7769-cad-tech-slides-chunk/521008) |
| 2910 | 33.5 in square in its [CAD](https://www.chiefdelphi.com/t/2910-cad-and-tech-binder-release-2026/521705). One constant in its robot code says 35.6 |
| 7558 | the 3D model in its [binder](https://binder.team7558.com): 27.5 in square frame |
| 498 | the drivetrain page shown in its [interview](https://www.youtube.com/watch?v=kO43zXK4Jc0): 27.5 in square frame. The video calls the robot Mild Weasel, FRS calls it Wild Weasel |
| 2481 | its [interview](https://www.youtube.com/watch?v=phBgiNvrYCc): 21 3/8 x 33 1/2 in frame |
| 4414 | [team binder](https://2026.team4414.com): 25 x 32 frame with cut rear corners. Which side is the front is inferred |
| 1114 | [robot code](https://github.com/Simbotics/2026-Simbot-Tim) |
| 1678 | [robot page](https://www.citruscircuits.org/2026-robot) |
| 9999 | [WCP code](https://github.com/wcpllc/2026CompetitiveConcept) |
| 1833 | [robot code](https://github.com/team1833/2026-public) |
| 9496, 6329 | models made from the teams' CAD in [frc-3d-sim](https://github.com/ryanabraham1/frc-3d-sim) |
| 6328 | [robot code](https://github.com/Mechanical-Advantage/RobotCode2026Public) |
| 254* | [team binder](https://binder.team254.com/2026/): 25 x 29 frame. Which side is the front is not stated |
| 2056* | [forum answer](https://www.chiefdelphi.com/raw/502550/187): the year is inferred |
| 125* | the narrow rear is described in its [interview](https://www.youtube.com/watch?v=Kzn_t-LsDB8), without sizes |
| 118*, 5460*, 9785* | no size found, so a 27 in square frame is used. The two turrets of 118 are in its [interview](https://www.youtube.com/watch?v=Afqf3cBDQfg) |

- **Trench:** 4946 is about 30 in tall, over the 22.25 in limit. For 1114 sources disagree, and for 2481 it is a guess from its 115 fuel.
- **Hoppers:** 498, 1678 and 5460 have a hopper that adds about 30 fuel when raised, and only fit the trench with it down. The exact split is approximate. It cannot be raised under the trench, or lowered while it holds more than the lower limit.
- **Aiming:** where nothing was published, robots that score at least 70% on the move get a turret. 5460's real turret only turns about 20 degrees each way, so here it aims with the chassis.
- **Passing:** 30 ft where no figure was listed.
- **Drawing:** every intake is drawn 9 in past the bumper, since the few published reaches are 8 to 12 in. Turrets are placed as in the CAD for 359, 1690 and 4946, and by eye for the rest. Fixed shooters are drawn at the rear. All of this is only for looks: fuel is picked up at the bumper, and collisions use the full rectangle.

## Physics

- "On move" is read as the share of shots that go in while driving. Shots from a standstill always go in. Turrets turn instantly.
- Push is shown but unused, because there is nothing to push.
- Chosen here for every robot: one turn a second, 60% speed on bumps, and shots that cross the ground at 300 in/s.
- Every robot starts with its front bumper on the starting line, in front of a bump.
- Physics runs at a fixed 16 steps a second, separate from drawing, so nothing moves more than 16 times a second. Below 4 frames a second the robot slows down, but the match clock keeps real time. Fuel contact is checked twice a step, so that only the front of the robot takes fuel in.
- Collisions use a separating axis test, without bounce or spin. Depot barriers do not slow robots.

## Memory and hardware

| Item | Bytes | Source |
|---|---|---|
| `FRS-CE.8xp` | 37,566 | build output |
| Code and constants | 37,490 | `z80-none-elf-size` |
| Static variables | 31,870, of which 24,027 is the saved robot picture | `z80-none-elf-size` |
| Room for static data and heap | 60,690 | toolchain defaults, `BSSHEAP_LOW`/`HIGH` |
| Two 320x240 8-bit buffers | 153,600 | all of video memory |

- The calculator has 256 KB of RAM, but a program does not get all of it. The 60,690-byte region is the budget for simulation state.
- No dynamic allocation in this code.
- The eZ80 has no floating-point unit, so the code uses integers only. The screen is redrawn only when something changes.
- At every zoom only what changed since the last frame is repainted, until the camera jumps. Counted on a computer, the pixels written per frame while driving went from v0.8's 7,100 to 4,300 at 1x, 88,000 to 15,000 at 2x and 88,000 to 48,000 at 4x. An eZ80 interpreter running the real program and graphx puts driving at about 15 frames a second at every zoom, against 9, 7 and 6 for v0.7. The calculator itself has not been timed yet.
- A picture of the robot is saved while it is not turning. For drawing, its direction is rounded to 1/128 of a turn.
- Everything is compiled with `-Oz`. At `-O1` and `-O2` this compiler loses the stack in `render_field_begin`, and the program crashes as it opens. A program can be about 64 KB at most.
- 256 palette colours at 5 bits per channel. The original's dark panel colours merge into the background at that depth, so they are lightened.

## Limitations

- It is a program (`.8xp`), not a TI Flash App, so it needs a launcher on newer OS versions.
- It does not power off when idle. Exit when you are done.
- The alliance setting is kept in RAM, so a RAM reset clears it.
- No tower climbing, penalties or ranking points yet.
- The frame rate is shown at the bottom right, up to 16. It has not been recorded for this version.
- Single player, with no other robots.
- Not reproduced: the 3D robot, the Mona Sans font, transparency, multiplayer, ranked, leaderboards, accounts, replays, the seasonal theme and sponsor branding.
