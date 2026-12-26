# Technical notes

Memory, speed and the hardware FRS-CE runs on. Back to the [README](../README.md).

| Item | Bytes | Source |
|---|---|---|
| `FRSCEREBUILT.8xp` | 42,125, and 37,050 of static variables | build output, `z80-none-elf-size` |
| `FRSCECRESCENDO.8xp` | 40,135, and 32,860 of static variables | the same |
| Saved robot picture, in the static variables | 25,887 | the same |
| Room for static data and heap | 60,690 | toolchain defaults, `BSSHEAP_LOW`/`HIGH` |
| Two 320x240 8-bit buffers | 153,600 | all of video memory |

- The calculator has 256 KB of RAM, but a program does not get all of it. The 60,690-byte region is the budget for simulation state.
- No dynamic allocation in this code.
- The program needs GRAPHX 14, KEYPADC 2 and FILEIOC 8 or newer.
- Best scores are 10 bytes per robot, found by team name, so robots can be added or reordered without mixing them up.
- The eZ80 has no floating-point unit, so the code uses integers only. The screen is redrawn only when something changes.
- At every zoom only what changed since the last frame is repainted, until the camera jumps. Counted on a computer for REBUILT, the pixels written per frame while driving went from v0.8's 7,100 to 4,300 at 1x, 88,000 to 15,000 at 2x and 88,000 to 48,000 at 4x. An eZ80 interpreter running the real program and graphx puts REBUILT at about 15 frames a second while driving, at every zoom, against 9, 7 and 6 for v0.7. The limit is 16. On a real TI-84 Plus CE-T, v0.10 showed 16 at 2x and 4x.
- CRESCENDO runs 24 steps and frames a second (`STEPS` in its `game.mk`). In the same interpreter its frames take 16 to 25 ms on average at 1x and 2x and 25 to 32 ms at 4x, of the 42 there are. At 4x about 1 in 10 takes longer, mostly when the camera jumps. This has not been timed on a calculator.
- Slanted shapes are filled by `fill_convex`: `gfx_FillTriangle` divides twice on every line, which took a third of a frame at 4x.
- A picture of the robot is saved while it is not turning. For drawing, its direction is rounded to 1/128 of a turn.
- Everything is compiled with `-Oz`. At `-O1` and `-O2` this compiler loses the stack in `render_field_begin`, and the program crashes as it opens. A program can be about 64 KB at most.
- 256 palette colours at 5 bits per channel. The original's dark panel colours merge into the background at that depth, so they are lightened.
