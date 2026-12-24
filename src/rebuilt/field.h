#ifndef FIELD_H
#define FIELD_H

#include <stdint.h>

/* REBUILT field geometry, for drawing now and collisions later. No calculator headers.
   Origin: blue alliance wall, scoring-table side. +x runs to the red wall, +y away from the table
   (the WPILib frame). One unit is 1/8 inch, so the field fits the eZ80's 24-bit int with room to scale. */

#define FIELD_UNITS(inches) ((int16_t)((inches) * 8 + ((inches) < 0 ? -0.5 : 0.5)))
#define FIELD_LENGTH FIELD_UNITS(651.22)
#define FIELD_WIDTH  FIELD_UNITS(317.69)

typedef enum { ALLIANCE_BLUE, ALLIANCE_RED } alliance_t;

typedef enum {
    FIELD_ZONE,        /* alliance zone floor */
    FIELD_START_LINE,
    FIELD_WALL,        /* alliance wall, outside the carpet */
    FIELD_OUTPOST,     /* opening in the alliance wall */
    FIELD_TOWER_BASE,
    FIELD_DEPOT,       /* one barrier of the U-shaped frame */
    FIELD_BUMP,
    FIELD_TRENCH_BASE, /* solid part beside the bump */
    FIELD_HUB,
    FIELD_UPRIGHT,
    FIELD_RUNG,        /* overhead */
    FIELD_TRENCH_ARM,  /* overhead: robots drive under it */
} field_kind_t;

typedef struct {
    int16_t x0, y0, x1, y1;
} field_rect_t;

typedef struct {
    uint8_t kind; /* field_kind_t */
    field_rect_t rect;
} field_element_t;

#define FIELD_ELEMENT_COUNT 18

/* Blue half, in bottom-to-top drawing order. */
extern const field_element_t field_elements[FIELD_ELEMENT_COUNT];

/* The element's rectangle for one alliance. Red is the blue half turned 180 degrees. */
field_rect_t field_rect(const field_element_t *element, alliance_t alliance);

#endif
