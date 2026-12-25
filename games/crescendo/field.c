#include "field.h"

#include <stdlib.h>

#define LEG FIELD_UNITS(6) /* half a leg's width */
#define COS30 222
#define SIN30 128

/* One solid for each alliance, as mirror images. The first is the blue side's. */
static void add(box_t *solid, int x, int y, int hx, int hy, int c, int s)
{
    solid[0] = (box_t){ x, y, hx, hy, c, s };
    solid[1] = (box_t){ FIELD_LENGTH - x, y, hx, hy, c, -s };
}

void field_solids(box_t solids[FIELD_SOLIDS])
{
    const int slab = FIELD_UNITS(9); /* half the thickness of the pieces that make the slanted sides */
    const int side_x = SUBWOOFER_X / 2 - slab * SIN30 / 256;
    const int side_y = (SUBWOOFER_HALF + SUBWOOFER_WALL) / 2 - slab * COS30 / 256;
    const int side = FIELD_UNITS(20.9); /* half the length of a slanted side */
    const int leg_x = STAGE_LEG_X - LEG * SIN30 / 256, leg_y = STAGE_LEG_Y - LEG * COS30 / 256;
    const int depth = FIELD_UNITS(20);

    add(solids, SUBWOOFER_X / 2, SPEAKER_Y, SUBWOOFER_X / 2, SUBWOOFER_HALF, 256, 0);
    add(solids + 2, side_x, SPEAKER_Y + side_y, side, slab, COS30, -SIN30);
    add(solids + 4, side_x, SPEAKER_Y - side_y, side, slab, COS30, SIN30);
    add(solids + 6, PODIUM_X + LEG, STAGE_Y, LEG, LEG, 256, 0);
    add(solids + 8, leg_x, STAGE_Y + leg_y, LEG, LEG, SIN30, COS30);
    add(solids + 10, leg_x, STAGE_Y - leg_y, LEG, LEG, SIN30, -COS30);
    /* The blue source is at the red end. */
    add(solids + 12, FIELD_LENGTH - (SOURCE_X / 2 - depth * SIN30 / 256), SOURCE_Y / 2 - depth * COS30 / 256,
        FIELD_UNITS(42.9), depth, COS30, SIN30);
}

/* ponytail: the zone is taken as the triangle between the legs. The real one has six sides and is a little larger. */
bool field_in_stage(const box_t *box, alliance_t alliance)
{
    const int x = field_x(box->x, alliance), y = abs(box->y - STAGE_Y);
    const int c = abs(box->c), s = abs(box->s);
    const int extent_x = (box->hx * c + box->hy * s) >> 8;
    /* Upper edge: from the podium, rising 50.79 in over 94.12. Its normal is (-122, 225) / 256. Folding y makes the
       lower edge the same one; the box is measured by its larger reach, so a corner can count a little early. */
    const int reach = (extent_x * 122 + ((box->hx * s + box->hy * c) >> 8) * 225) >> 8;
    return x + extent_x >= PODIUM_X && x - extent_x <= STAGE_LEG_X &&
           ((y * 225 - (x - PODIUM_X) * 122) >> 8) <= reach;
}
