#include "field.h"

field_rect_t field_corner(alliance_t alliance)
{
    if (alliance == ALLIANCE_RED)
        return (field_rect_t){ FIELD_LENGTH - CORNER, FIELD_WIDTH - CORNER, FIELD_LENGTH, FIELD_WIDTH };
    return (field_rect_t){ 0, 0, CORNER, CORNER };
}

field_rect_t field_climb(void)
{
    const int x = FIELD_LENGTH / 2, y = FIELD_WIDTH / 2;
    return (field_rect_t){ x - CLIMB, y - CLIMB, x + CLIMB, y + CLIMB };
}

void field_solids(box_t solids[FIELD_SOLIDS])
{
    solids[0] = (box_t){ FIELD_LENGTH / 2, FIELD_WIDTH / 2, POST_HALF, POST_HALF, 256, 0 };
    for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++)
        solids[1 + a] = (box_t){ FIELD_LENGTH / 2, field_y(FIELD_UNITS(20), a), FIELD_UNITS(2), FIELD_UNITS(12), 256, 0 };
}
