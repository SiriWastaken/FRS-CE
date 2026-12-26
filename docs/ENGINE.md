# The engine

Everything in `src/` is shared by all games. A game is only a folder in `games/`. Back to the [README](../README.md).

## The rule

Once the engine is locked, a new game does not change `src/`. If it cannot be made without that, the change is made on its own first, and every game has to pass `make -j check` and look the same as before.

## What it does for a game

| Need | Where |
|---|---|
| Swerve, X-drive, mecanum, H-drive, tank, tank on omni wheels | `drive_robot` in `src/engine/drive.h` |
| Fields of any size, 12 ft or 54 ft | `src/engine/view.h` works it out from `FIELD_LENGTH` and `FIELD_WIDTH` |
| Being stopped by structures and walls | `drive_settle` |
| A few pieces, of several kinds: taking in, pushing, carrying, throwing, counting them in an area | `src/engine/loose.h`, drawn by `src/draw/render_loose.h` |
| Heavy pieces that the robot pushes | `loose_shove` |
| Hundreds of one piece | copy `games/rebuilt/fuel.c` |
| Match periods and the arena timer | `src/engine/periods.h` |
| Aiming a robot without a turret | `src/engine/aim.h` |
| Random numbers | `src/engine/random.h` |
| One score for both robots | `.teamwork` in the game's `game_info` |
| Best scores | nothing to do, except to choose `.save` |

`games/sandbox` has an example of each. Climbing is up to the game, because every game scores it in its own way: see `sim_special` there.

## What it does not do

- Other robots: no opponents, partners or defence.
- Pieces do not collide with each other. Stacks are a number on a piece, not something that can fall over.
- Only one special key.
- On a tank drive the arrows steer. The two sides cannot be driven separately.
- How much slower mecanum and H-drive strafe, and how far omni wheels slide, are estimates.

## Before it is locked as `engine-v1`

- [x] REBUILT and CRESCENDO use it, and are drawn exactly as before.
- [x] The sandbox uses every part of it.
- [ ] It has run on a real calculator, with a steady frame rate in the sandbox.
- [ ] A real tank drive game on a 12 ft field was made without changing `src/`.
