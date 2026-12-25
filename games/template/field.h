#ifndef FIELD_H
#define FIELD_H

#include "collide.h"
#include "units.h"

/* Field geometry, in field units. No calculator headers. */

/* The shared code needs these two. A field up to 653 x 400 in fits the screen at 1x (VIEW_SCALE in src/engine/view.h). */
#define FIELD_LENGTH FIELD_UNITS(651.22)
#define FIELD_WIDTH  FIELD_UNITS(317.69)

#define ZONE_X   FIELD_UNITS(120) /* depth of the alliance zones */
#define BLOCK_X  FIELD_UNITS(200) /* centre of blue's block */
#define BLOCK_HX FIELD_UNITS(20)  /* half its size */
#define BLOCK_HY FIELD_UNITS(30)

/* A blue x for either alliance. This field is a mirror image; one that is turned around needs a field_y too. */
static inline int field_x(int x, alliance_t alliance)
{
    return alliance == ALLIANCE_RED ? FIELD_LENGTH - x : x;
}

/* What robots cannot drive through: one block for each alliance. */
#define FIELD_SOLIDS 2
void field_solids(box_t solids[FIELD_SOLIDS]);

#endif
