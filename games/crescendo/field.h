#ifndef FIELD_H
#define FIELD_H

#include "collide.h"
#include "units.h"

/* CRESCENDO field geometry, in field units. No calculator headers. Points are the blue half; red is its mirror image
   (this field is not turned around like REBUILT's). Sources are listed in README.md. */

#define FIELD_LENGTH FIELD_UNITS(651.22)
#define FIELD_WIDTH  FIELD_UNITS(323.28)

#define WING_X       FIELD_UNITS(229.2)   /* far side of the wing's tape */
#define START_X      FIELD_UNITS(76.125)  /* far side of the starting zone's tape */
#define SPEAKER_X    FIELD_UNITS(9)       /* middle of the opening */
#define SPEAKER_Y    FIELD_UNITS(218.42)
#define SPEAKER_HALF FIELD_UNITS(20.7)
#define AMP_X        FIELD_UNITS(72.455)
#define AMP_HALF     FIELD_UNITS(12)
#define AMP_ZONE_X   FIELD_UNITS(130)
#define AMP_ZONE_Y   (FIELD_WIDTH - FIELD_UNITS(17.75))

/* The subwoofer's face, and where its slanted sides meet the wall. */
#define SUBWOOFER_X    FIELD_UNITS(36.125)
#define SUBWOOFER_HALF FIELD_UNITS(20.95)
#define SUBWOOFER_WALL FIELD_UNITS(41.8)

/* The outer faces of the three stage legs. */
#define PODIUM_X     FIELD_UNITS(126.75)
#define STAGE_Y      FIELD_UNITS(161.64)
#define STAGE_LEG_X  FIELD_UNITS(220.87)
#define STAGE_LEG_Y  FIELD_UNITS(50.79) /* from STAGE_Y */

/* The source wall cuts off the corner of the field. This is the red source, which is on the blue side. */
#define SOURCE_X     FIELD_UNITS(74.3)
#define SOURCE_Y     FIELD_UNITS(42.87)

/* A blue x for either alliance. */
static inline int field_x(int x, alliance_t alliance)
{
    return alliance == ALLIANCE_RED ? FIELD_LENGTH - x : x;
}

/* What robots and notes cannot go through. The stage core is high enough to drive under. */
#define FIELD_SOLIDS 14
#define FIELD_SOLID_SOURCE 12 /* index of the blue alliance's source; the red one follows */
void field_solids(box_t solids[FIELD_SOLIDS]);

/* Index of the blue stage legs, every other one: the odd ones are red. */
#define FIELD_SOLID_LEGS 6

/* True if any part of the box is over this alliance's stage. */
bool field_in_stage(const box_t *box, alliance_t alliance);

#endif
