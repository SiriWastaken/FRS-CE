#include "field.h"

void field_solids(box_t solids[FIELD_SOLIDS])
{
    /* Centre, half its size, and the cosine and sine of its angle times 256. */
    for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++)
        solids[a] = (box_t){ field_x(BLOCK_X, a), FIELD_WIDTH / 2, BLOCK_HX, BLOCK_HY, 256, 0 };
}
