#ifndef FIELD_H
#define FIELD_H

#include "collide.h"
#include "units.h"

/* Field geometry, in field units. No calculator headers. */

/* The shared code needs these two. The camera scales to fit them: 12 ft FTC and VEX fields work too. */
#define FIELD_LENGTH FIELD_UNITS(651.22)
#define FIELD_WIDTH  FIELD_UNITS(317.69)

#define ZONE_X   FIELD_UNITS(120) /* depth of the alliance zones */
#define BLOCK_X  FIELD_UNITS(200) /* centre of blue's block */
#define BLOCK_HX FIELD_UNITS(20)  /* half its size */
#define BLOCK_HY FIELD_UNITS(30)

/* What robots cannot drive through: one block for each alliance. */
#define FIELD_SOLIDS 2
void field_solids(box_t solids[FIELD_SOLIDS]);

#endif
