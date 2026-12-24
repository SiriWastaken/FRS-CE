#include "field.h"

/* Dimensions in inches. Sources are listed in README.md. */
#define WIDTH   317.69
#define MID_Y   (WIDTH / 2)
#define HUB_X   182.11 /* wall to hub centre */
#define HUB_R   23.5
#define BUMP_R  22.2
#define BUMP_Y  (MID_Y - HUB_R - 73.0) /* bump edge nearest the guardrail */
#define OPEN_Y  50.34                  /* drive-through width of the trench */
#define TOWER_Y 147.47
#define DEPOT_Y 234.775

#define RECT(x0, y0, x1, y1) { FIELD_UNITS(x0), FIELD_UNITS(y0), FIELD_UNITS(x1), FIELD_UNITS(y1) }

const field_element_t field_elements[FIELD_ELEMENT_COUNT] = {
    { FIELD_ZONE,        RECT(0, 0, 156.6, WIDTH) },
    { FIELD_START_LINE,  RECT(156.6, 0, 158.6, WIDTH) },
    { FIELD_WALL,        RECT(-6, 0, 0, WIDTH) },
    { FIELD_OUTPOST,     RECT(-6, 26.22 - 16, 0, 26.22 + 16) },
    { FIELD_TOWER_BASE,  RECT(0, TOWER_Y - 19.5, 45.18, TOWER_Y + 19.5) },
    { FIELD_DEPOT,       RECT(24, DEPOT_Y - 21, 27, DEPOT_Y + 21) },
    { FIELD_DEPOT,       RECT(0, DEPOT_Y - 21, 24, DEPOT_Y - 18) },
    { FIELD_DEPOT,       RECT(0, DEPOT_Y + 18, 24, DEPOT_Y + 21) },
    { FIELD_BUMP,        RECT(HUB_X - BUMP_R, BUMP_Y, HUB_X + BUMP_R, MID_Y - HUB_R) },
    { FIELD_BUMP,        RECT(HUB_X - BUMP_R, MID_Y + HUB_R, HUB_X + BUMP_R, WIDTH - BUMP_Y) },
    { FIELD_TRENCH_BASE, RECT(HUB_X - HUB_R, OPEN_Y, HUB_X + HUB_R, BUMP_Y) },
    { FIELD_TRENCH_BASE, RECT(HUB_X - HUB_R, WIDTH - BUMP_Y, HUB_X + HUB_R, WIDTH - OPEN_Y) },
    { FIELD_HUB,         RECT(HUB_X - HUB_R, MID_Y - HUB_R, HUB_X + HUB_R, MID_Y + HUB_R) },
    { FIELD_UPRIGHT,     RECT(40, TOWER_Y - 17.625, 43.5, TOWER_Y - 16.125) },
    { FIELD_UPRIGHT,     RECT(40, TOWER_Y + 16.125, 43.5, TOWER_Y + 17.625) },
    { FIELD_RUNG,        RECT(40.92, TOWER_Y - 23.5, 42.58, TOWER_Y + 23.5) },
    { FIELD_TRENCH_ARM,  RECT(HUB_X - 2, 0, HUB_X + 2, OPEN_Y) },
    { FIELD_TRENCH_ARM,  RECT(HUB_X - 2, WIDTH - OPEN_Y, HUB_X + 2, WIDTH) },
};

field_rect_t field_rect(const field_element_t *element, alliance_t alliance)
{
    field_rect_t r = element->rect;
    if (alliance == ALLIANCE_RED)
        return (field_rect_t){ FIELD_LENGTH - r.x1, FIELD_WIDTH - r.y1, FIELD_LENGTH - r.x0, FIELD_WIDTH - r.y0 };
    return r;
}
