# REBUILT (2026)

What this version of the game copies from the real one, and where the numbers come from.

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
