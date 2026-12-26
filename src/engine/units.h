#ifndef UNITS_H
#define UNITS_H

#include <stdbool.h>
#include <stdint.h>

/* Field units and the types every game shares. No calculator headers.
   Origin: blue alliance wall, scoring-table side. +x runs to the red wall, +y away from the table (the WPILib frame).
   One unit is 1/8 inch, so a field fits the eZ80's 24-bit int with room to scale. */

#ifndef SIM_STEPS_PER_SECOND /* a game can set STEPS in its game.mk */
#define SIM_STEPS_PER_SECOND 16
#endif

/* Position units (field units times 256) per step, from inches per second. */
#define STEP_SPEED(ips) ((int)((ips) * 8L * 256 / SIM_STEPS_PER_SECOND))

#define FIELD_UNITS(inches) ((int16_t)((inches) * 8 + ((inches) < 0 ? -0.5 : 0.5)))

typedef enum { ALLIANCE_BLUE, ALLIANCE_RED } alliance_t;

typedef struct {
    int16_t x0, y0, x1, y1;
} field_rect_t;

/* A blue x for either alliance. FIELD_LENGTH is in the game's field.h. A field that is turned around needs field_y too. */
#define field_x(x, alliance) ((alliance) == ALLIANCE_RED ? FIELD_LENGTH - (x) : (x))
#define field_y(y, alliance) ((alliance) == ALLIANCE_RED ? FIELD_WIDTH - (y) : (y))

/* A robot's outline seen from above. The trapezoid is narrower at the rear only. */
typedef enum { SHAPE_RECTANGLE, SHAPE_CHAMFERED, SHAPE_ROUND, SHAPE_TRAPEZOID } robot_shape_t;

/* The keys held: x and y are the arrows as they point on the screen, +turn is counter-clockwise. Each is -1, 0 or 1.
   What they do depends on the drivetrain, see drive.h. */
typedef struct {
    int x, y, turn;
    bool shoot;
} drive_t;

#endif
