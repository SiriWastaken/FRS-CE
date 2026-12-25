# CRESCENDO (2024)

What this version of the game copies from the real one, and where the numbers come from.

## Playing

- The robot holds one NOTE, shown by the gold body, and starts with one. It takes the next in at the front. While it holds one, others are pushed.
- Hold Alpha to shoot. In range of your speaker it scores there; from farther away it passes to your wing. The bottom bar says which. Robots without a turret shoot over their back, so the intake keeps facing the field.
- Touch the top wall at your amp (gold, on the wall) and hold Alpha to score in it. After 2 amp notes, X,T,θ,n amplifies the speaker for 10 seconds or 4 notes. The subwoofer is gold meanwhile.
- An empty robot touching your source gets a note, one a second, 45 in all. Your source is the corner at the far end, in your colour.
- Robots drive under the stage, but its three legs stop them.

## Match and scoring

| | AUTO | TELEOP |
|---|---|---|
| Leave the starting zone | 2 | |
| Amp note | 2 | 1 |
| Speaker note | 5 | 2, or 5 amplified |
| Under your stage at the end (PARK) | | 1 |

AUTO is 15 s, then 3 s disabled, TELEOP 2:15, then 5 s in which notes in the air still count. All from sections 6.3 to 6.5 of the [2024 game manual](https://firstfrc.blob.core.windows.net/frc2024/Manual/2024GameManual.pdf).

Differences from the real game:

- The player drives in AUTO.
- No climbing, trap, spotlight, harmony, Coopertition, ranking points, penalties or other robots.
- PARK is checked against the triangle between the stage's legs. The real zone has six sides and is a little larger.
- Rule G414 is kept: a pass from the opponent's wing lands short of your own.
- The human player gives a note only when the robot touches the source.
- Notes do not collide with each other. Notes in the air pass over everything.

## Field

Blue is on the left. Positions use the WPILib frame in units of 1/8 inch. Red is blue's mirror image.

| Element | Size used (in) | Source |
|---|---|---|
| Field | 651.22 x 323.28 | FieldConstants |
| Wing, starting zone | 229.2 and 76.125 deep | FieldConstants, manual 5.2 |
| Subwoofer | 36.125 deep, 41.9 wide at the front, centre 218.42 | manual 5.6.1, FieldConstants |
| Amp | 24 wide, centre 72.455 from the wall | manual 5.3, FieldConstants |
| Amp zone | 130 x 17.75 | manual 5.2 |
| Stage legs | outer faces at 126.75 and 220.87 from the wall, 101.6 apart | FieldConstants |
| Source | 30 degree wall across the corner | through AprilTags 1 and 2 |
| Notes | 14 across with a 10 hole; 3 at 114 in, 5 on the centre line, 66 apart | FieldConstants |

FieldConstants is the file of that name in team 6328's public 2024 robot code. `make check` compares the sources, speaker, amp and stage with the tag positions in WPILib's 2024 AprilTag layout. The legs are drawn and hit as 12 in squares, which is a guess.

## Robots

| Team | Robot | Speed ft/s | Accuracy | Range ft | Shot delay s | Amp s | Aims with | Size in |
|---|---|---|---|---|---|---|---|---|
| 254 The Cheesy Poofs | Vortex | 17.7 | 97% | 18.4 | 0.20 | 0.5 | Turret | 34 x 34 |
| 1678 Citrus Circuits | Nik | 16.1 | 100% | 20.7 | 0.15 | 0.5 | Chassis | 33 x 33 |
| 7558 ALT-F4 | Ventura | 14.8 | 90% | 14.8 | 0.35 | 0.6 | Chassis* | 34 x 34* |
| 5940 BREAD | Roti | 18.0 | 96% | 19.7 | 0.30 | 0.6 | Chassis | 32 x 32* |

Speed, accuracy, range, shot delay and amp time come from the robot pages on [FRS](https://frsim.com). Those pages also give climb and trap times, which this game does not use. Anything marked * is an estimate, **not real team data**. So are two figures on the select screen for all four: acceleration (28 ft/s2) and the accuracy while driving, which is taken to be the same as standing still.

Sizes are with bumpers. The sources give the bare frame, so 3.5 in is added on each side.

| Team | Source |
|---|---|
| 254 | [technical binder](https://media.team254.com/2024/10/8f2607a0-2024-Tech-Binder.pdf): 27 x 27 frame, turret. The turret's place is in its [robot code](https://github.com/Team254/FRC-2024-Public) |
| 1678 | [robot page](https://www.citruscircuits.org/2024-robot): 26 x 26 drivetrain, shooter at the back. Its [code](https://github.com/frc1678/C2024-Public) aims with the drivetrain |
| 5940 | [robot code](https://github.com/BREAD5940/2024-Onseason) aims with the drivetrain. Its wheels are 20 in apart, so a frame of about 25 in is assumed |
| 7558 | nothing found, so the usual 27 in frame and no turret are used |

**EVEN, FAST, LONG and TURN are made up**, to play differently from each other.

Chosen here for every robot: one turn a second, and notes that cross the ground at 480 in/s. The shot delay runs from pressing Alpha, or from picking up a note with it held. Times are rounded up to a sixteenth of a second.

## Check on the calculator

1. Hold Alpha at the start: it scores 5 without moving (now and then a robot under 100% misses). Driving ahead then picks up the middle note and scores 2 for leaving.
2. The clock stops for 3 seconds after 15, then shows 2:15.
3. At the amp the bottom bar says `Note: amp`. Two of them, then X,T,θ,n: the subwoofer turns gold and speaker notes score 5.
4. Drive under the stage at 1x, 2x and 4x. No marks should stay behind.
5. The far corner in your colour hands out notes.
