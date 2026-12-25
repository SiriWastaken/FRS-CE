# CRESCENDO (2024)

What this version of the game copies from the real one, and where the numbers come from.

## Playing

- The robot holds one NOTE, shown by the gold body, and starts with one. It takes the next in at the front. While it holds one, others are pushed.
- Hold Alpha to shoot. In range of your speaker it scores there; from farther away it passes to your wing. The bottom bar says which. Robots without a turret shoot over their back, so the intake keeps facing the field.
- Touch the top wall at your amp (gold, on the wall) and press Alpha to score in it. After 2 amp notes, X,T,θ,n amplifies the speaker for 10 seconds or 4 notes. The subwoofer is gold meanwhile.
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

**EVEN, FAST, LONG and TURN are made up**, to play differently from each other. No real team's figures are in this game. To add a robot, add a line to `robots.c` with figures you can point to a source for.

Chosen here for every robot: one turn a second, and notes that cross the ground at 480 in/s. Shots from a standstill in range always go in.

## Check on the calculator

1. Alpha at the start scores 5 without moving. Driving ahead then picks up the middle note and scores 2 for leaving.
2. The clock stops for 3 seconds after 15, then shows 2:15.
3. At the amp the bottom bar says `Note: amp`. Two of them, then X,T,θ,n: the subwoofer turns gold and speaker notes score 5.
4. Drive under the stage at 1x, 2x and 4x. No marks should stay behind.
5. The far corner in your colour hands out notes.
