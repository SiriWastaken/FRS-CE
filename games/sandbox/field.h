#ifndef FIELD_H
#define FIELD_H

#include "collide.h"
#include "units.h"

/* A made-up 12 ft field, in field units. No calculator headers. */

#define FIELD_LENGTH FIELD_UNITS(144)
#define FIELD_WIDTH  FIELD_UNITS(144)

#define CORNER    FIELD_UNITS(36) /* side of the scoring corners, one for each alliance */
#define POST_HALF FIELD_UNITS(3)  /* half the post in the middle */
#define CLIMB     FIELD_UNITS(8)  /* half the area around it to climb from */

field_rect_t field_corner(alliance_t alliance);
field_rect_t field_climb(void);

/* What robots cannot drive through: the post and a barrier on each side of it. */
#define FIELD_SOLIDS 3
void field_solids(box_t solids[FIELD_SOLIDS]);

#endif
