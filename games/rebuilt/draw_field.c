#include "render_parts.h"

#include "draw.h"

/* Colour of each element kind, blue then red. */
static const uint8_t colors[][2] = {
    [FIELD_ZONE]        = { C_ZONE_BLUE, C_ZONE_RED },
    [FIELD_START_LINE]  = { C_BLUE, C_RED },
    [FIELD_WALL]        = { C_BLUE, C_RED },
    [FIELD_OUTPOST]     = { C_GOLD, C_GOLD },
    [FIELD_TOWER_BASE]  = { C_DISC, C_DISC },
    [FIELD_DEPOT]       = { C_BLUE, C_RED },
    [FIELD_BUMP]        = { C_BUMP_BLUE, C_BUMP_RED },
    [FIELD_TRENCH_BASE] = { C_BLUE, C_RED },
    [FIELD_HUB]         = { C_BLUE, C_RED },
    [FIELD_UPRIGHT]     = { C_METAL, C_METAL },
    [FIELD_RUNG]        = { C_BLUE, C_RED },
    [FIELD_TRENCH_ARM]  = { C_METAL, C_METAL },
};

uint8_t field_lights(const sim_t *sim)
{
    return match_hub_active(&sim->match, ALLIANCE_BLUE) | match_hub_active(&sim->match, ALLIANCE_RED) << 1;
}

/* Hexagonal opening, 41.7 in across its flats, with corners pointing along the field. */
static void add_opening(const view_t *view, field_rect_t hub)
{
    const int cx = (hub.x0 + hub.x1) / 2, cy = (hub.y0 + hub.y1) / 2;
    const int corner = FIELD_UNITS(24.07), side = FIELD_UNITS(20.85);

    const int west = cx - corner / 2, east = cx + corner / 2, top = cy + side, bottom = cy - side;

    /* All triangles, so that every edge ends on the same pixel. */
    background_add_triangle(view, C_DISC, (int[3][2]){ { cx - corner, cy }, { west, top }, { west, bottom } });
    background_add_triangle(view, C_DISC, (int[3][2]){ { west, top }, { east, top }, { west, bottom } });
    background_add_triangle(view, C_DISC, (int[3][2]){ { east, top }, { east, bottom }, { west, bottom } });
    background_add_triangle(view, C_DISC, (int[3][2]){ { cx + corner, cy }, { east, top }, { east, bottom } });
}

static void add_element(const view_t *view, const field_element_t *element, alliance_t alliance, uint8_t lights)
{
    field_rect_t r = field_rect(element, alliance);
    const uint8_t color = colors[element->kind][alliance];

    if (element->kind >= FIELD_RUNG) {
        background_add_overhead(view, color, r);
        return;
    }
    const bool dark = element->kind == FIELD_HUB && !(lights >> alliance & 1); /* its lights are off */
    background_add(view, dark ? C_MUTED : color, r);
    if (element->kind == FIELD_HUB) {
        add_opening(view, r);
    } else if (element->kind == FIELD_BUMP) {
        const int16_t ridge = (r.x0 + r.x1) / 2;
        r.x0 = ridge - FIELD_UNITS(0.5);
        r.x1 = ridge + FIELD_UNITS(0.5);
        background_add(view, alliance == ALLIANCE_RED ? C_RED : C_BLUE, r);
    }
}

/* Paints almost nothing twice: filling is most of the work of a full frame. */
void field_draw(const view_t *view, uint8_t lights)
{
    const int16_t mid = FIELD_LENGTH / 2, half_line = FIELD_UNITS(1), zone = FIELD_UNITS(156.6);

    background_add(view, C_CARPET, (field_rect_t){ zone, 0, FIELD_LENGTH - zone, FIELD_WIDTH });
    background_add(view, C_INK, (field_rect_t){ mid - half_line, 0, mid + half_line, FIELD_WIDTH });
    for (uint8_t i = 0; i < FIELD_ELEMENT_COUNT; i++) {
        add_element(view, &field_elements[i], ALLIANCE_BLUE, lights);
        add_element(view, &field_elements[i], ALLIANCE_RED, lights);
    }
}
