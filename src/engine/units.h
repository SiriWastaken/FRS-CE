#ifndef UNITS_H
#define UNITS_H

#include <stdbool.h>
#include <stdint.h>

/* Field units and the types every game shares. No calculator headers.
   Origin: blue alliance wall, scoring-table side. +x runs to the red wall, +y away from the table (the WPILib frame).
   One unit is 1/8 inch, so a field fits the eZ80's 24-bit int with room to scale. */

#define FIELD_UNITS(inches) ((int16_t)((inches) * 8 + ((inches) < 0 ? -0.5 : 0.5)))

typedef enum { ALLIANCE_BLUE, ALLIANCE_RED } alliance_t;

typedef struct {
    int16_t x0, y0, x1, y1;
} field_rect_t;

/* A robot's outline seen from above. The trapezoid is narrower at the rear only. */
typedef enum { SHAPE_RECTANGLE, SHAPE_CHAMFERED, SHAPE_ROUND, SHAPE_TRAPEZOID } robot_shape_t;

/* Swerve command: x, y and turn are -1, 0 or 1. Field-relative; +turn is counter-clockwise. */
typedef struct {
    int x, y, turn;
    bool shoot;
} drive_t;

#endif
