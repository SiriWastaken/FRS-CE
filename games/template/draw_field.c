#include "render_parts.h"

#include "draw.h"

uint8_t field_lights(const sim_t *sim)
{
    (void)sim;
    return 0; /* nothing on this field changes its look */
}

/* The same rectangle for one alliance. */
static field_rect_t side(alliance_t alliance, int x0, int y0, int x1, int y1)
{
    if (alliance == ALLIANCE_RED)
        return (field_rect_t){ FIELD_LENGTH - x1, y0, FIELD_LENGTH - x0, y1 };
    return (field_rect_t){ x0, y0, x1, y1 };
}

void field_draw(const view_t *view, uint8_t lights)
{
    const int mid = FIELD_LENGTH / 2, half_line = FIELD_UNITS(1), middle = FIELD_WIDTH / 2;

    (void)lights;
    background_add(view, C_CARPET, (field_rect_t){ ZONE_X, 0, FIELD_LENGTH - ZONE_X, FIELD_WIDTH });
    background_add(view, C_INK, (field_rect_t){ mid - half_line, 0, mid + half_line, FIELD_WIDTH });
    for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++) {
        const uint8_t color = a == ALLIANCE_RED ? C_RED : C_BLUE;
        background_add(view, a == ALLIANCE_RED ? C_ZONE_RED : C_ZONE_BLUE, side(a, 0, 0, ZONE_X, FIELD_WIDTH));
        background_add(view, color, side(a, -FIELD_UNITS(6), 0, 0, FIELD_WIDTH)); /* alliance wall */
        background_add(view, color, side(a, BLOCK_X - BLOCK_HX, middle - BLOCK_HY, BLOCK_X + BLOCK_HX, middle + BLOCK_HY));
    }
}
