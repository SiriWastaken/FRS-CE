# Make another FRC game

This folder is a small game that builds, runs and passes its tests: a field with two blocks, two robots, a clock, and no game pieces. Copy it and change it one file at a time.

```sh
cp -r games/template games/mygame
make GAME=mygame check    # tests, on the computer
make GAME=mygame          # bin/<TARGET>
```

Change `games/mygame/game.mk` first. `NAME` is the name on the calculator: at most 8 capital letters and digits. `TARGET` is the file's name.

## Files

| File | What to put in it |
|---|---|
| `field.h`, `field.c` | The field's size and its structures, in 1/8 inch. `FIELD_LENGTH` and `FIELD_WIDTH` are required |
| `match.h`, `match.c` | The clock, the periods and the points |
| `robots.h`, `robots.c` | The robots. The first fields are used for drawing; the rest are yours |
| `sim.h`, `sim.c` | One step of the game: driving, taking in and shooting pieces |
| `pieces.h`, `draw_pieces.c` | How the game pieces are drawn |
| `draw_field.c` | How the field is drawn, as rectangles and triangles |
| `game.c` | The words: title, keys, robot figures, period names |
| `tests/test_*.c` | Tests of your rules. Each file is its own program |
| `tests/render.h` | Optional. Brings about rare situations in the drawing test. See CRESCENDO's |

`src/app/game.h` and `src/draw/render_parts.h` say what each function must do. The tests in `tests/` run for every game: menus, camera, and that repainting only what changed gives the same picture as drawing it all.

## Things that bite

- `int` has 24 bits on the calculator: at most 8,388,607. The tests run where it has 32, so they do not notice an overflow. A position times 256 fits; two positions multiplied do not.
- `src/engine/` already has drivetrains, a match clock, game pieces and random numbers: see [the engine](../../docs/ENGINE.md) before you write your own.
- There is no floating-point unit. Constants such as `FIELD_UNITS(47.5)` are worked out by the compiler and cost nothing.
- `field_lights` must change whenever `field_draw` would draw something else. Otherwise the old picture stays.
- `sim_step` must return true whenever something visible changed.
- Keep `-Oz` in the makefile. The other levels crash.
- Use real sizes and points from the game manual, and say where they come from. If you make up a robot, say so in the game.

`games/sandbox` has a small example of every part of the engine. `games/crescendo` is the better real game to read: few pieces and simple rules. `games/rebuilt` shows how to keep hundreds of pieces fast.
