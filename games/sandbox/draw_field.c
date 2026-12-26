#include "render_parts.h"

#include "draw.h"

uint8_t field_lights(const sim_t *sim)
{
    (void)sim;
    return 0;
}

void field_draw(const view_t *view, uint8_t lights)
{
    const field_rect_t climb = field_climb();
    box_t solids[FIELD_SOLIDS];

    (void)lights;
    background_add(view, C_CARPET, (field_rect_t){ 0, 0, FIELD_LENGTH, FIELD_WIDTH });
    background_add(view, C_ZONE_BLUE, field_corner(ALLIANCE_BLUE));
    background_add(view, C_ZONE_RED, field_corner(ALLIANCE_RED));
    background_add(view, C_LINE, climb);
    background_add(view, C_MUTED, (field_rect_t){ -FIELD_UNITS(2), 0, 0, FIELD_WIDTH });
    background_add(view, C_MUTED, (field_rect_t){ FIELD_LENGTH, 0, FIELD_LENGTH + FIELD_UNITS(2), FIELD_WIDTH });
    field_solids(solids);
    for (const box_t *solid = solids; solid < solids + FIELD_SOLIDS; solid++)
        background_add(view, C_INK, (field_rect_t){ solid->x - solid->hx, solid->y - solid->hy, solid->x + solid->hx, solid->y + solid->hy });
}
