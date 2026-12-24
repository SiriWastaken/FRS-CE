#include "render_parts.h"

#include <graphx.h>

#include "draw.h"
#include "field.h"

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

/* The background is remembered as a list of rectangles, back to front, and painted again wherever something
   was drawn on top of it. The hub openings are the only parts that are not rectangles. */
#define MAX_SCENE 48 /* 38 used */
#define MAX_OVERHEAD 6 /* a rung and two trench arms for each alliance */

typedef struct { area_t at; uint8_t color; } part_t;

static part_t scene[MAX_SCENE], overhead[MAX_OVERHEAD];
static uint8_t scene_count, overhead_count;
static struct { int16_t left, x0, x1, right, top, mid, bottom; } openings[2];
static view_t scene_view;
static uint8_t scene_lights;

uint8_t hub_lights(const match_t *match)
{
    return match_hub_active(match, ALLIANCE_BLUE) | match_hub_active(match, ALLIANCE_RED) << 1;
}

/* Thin parts are at least one pixel wide so they do not vanish at 1x. */
static area_t to_pixels(const view_t *view, field_rect_t r)
{
    area_t area = { view_screen_x(view, r.x0), view_screen_y(view, r.y1), view_screen_x(view, r.x1), view_screen_y(view, r.y0) };
    if (area.x1 <= area.x0)
        area.x1 = area.x0 + 1;
    if (area.y1 <= area.y0)
        area.y1 = area.y0 + 1;
    return area;
}

static bool in_view(const area_t *area)
{
    return area->x0 < VIEW_WIDTH && area->x1 > 0 && area->y0 < VIEW_BOTTOM && area->y1 > VIEW_TOP;
}

static void remember(area_t area, uint8_t color)
{
    if (in_view(&area) && scene_count < MAX_SCENE)
        scene[scene_count++] = (part_t){ area, color };
}

/* Paints and remembers. */
static void add_rect(const view_t *view, uint8_t color, field_rect_t r)
{
    const area_t area = to_pixels(view, r);
    if (!in_view(&area))
        return;
    remember(area, color);
    fill(color, area.x0, area.y0, area.x1 - area.x0, area.y1 - area.y0);
}

/* Hexagonal opening, 41.7 in across its flats, with corners pointing along the field. */
static void place_opening(const view_t *view, field_rect_t hub, alliance_t alliance)
{
    int cx = (hub.x0 + hub.x1) / 2, cy = (hub.y0 + hub.y1) / 2;
    int corner = FIELD_UNITS(24.07);
    int top = view_screen_y(view, cy + FIELD_UNITS(20.85)), bottom = view_screen_y(view, cy - FIELD_UNITS(20.85));

    openings[alliance].left = view_screen_x(view, cx - corner);
    openings[alliance].x0 = view_screen_x(view, cx - corner / 2);
    openings[alliance].x1 = view_screen_x(view, cx + corner / 2);
    openings[alliance].right = view_screen_x(view, cx + corner);
    openings[alliance].top = top;
    openings[alliance].mid = (top + bottom) / 2;
    openings[alliance].bottom = bottom;
}

static void draw_openings(const area_t *area)
{
    for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++) {
        const int left = openings[a].left, x0 = openings[a].x0, x1 = openings[a].x1, right = openings[a].right;
        const int top = openings[a].top, mid = openings[a].mid, bottom = openings[a].bottom;
        if (left >= area->x1 || right < area->x0 || top >= area->y1 || bottom < area->y0)
            continue;
        fill(C_DISC, x0, top, x1 - x0 + 1, bottom - top + 1);
        gfx_FillTriangle(left, mid, x0, top, x0, bottom);
        gfx_FillTriangle(right, mid, x1, top, x1, bottom);
    }
}

static void add_element(const view_t *view, const field_element_t *element, alliance_t alliance)
{
    field_rect_t r = field_rect(element, alliance);
    const uint8_t color = colors[element->kind][alliance];

    if (element->kind >= FIELD_RUNG) {
        const area_t area = to_pixels(view, r);
        if (in_view(&area))
            overhead[overhead_count++] = (part_t){ area, color };
        return;
    }
    const bool dark = element->kind == FIELD_HUB && !(scene_lights >> alliance & 1); /* its lights are off */
    add_rect(view, dark ? C_MUTED : color, r);
    if (element->kind == FIELD_HUB) {
        place_opening(view, r, alliance);
    } else if (element->kind == FIELD_BUMP) {
        int16_t ridge = (r.x0 + r.x1) / 2;
        r.x0 = ridge - FIELD_UNITS(0.5);
        r.x1 = ridge + FIELD_UNITS(0.5);
        add_rect(view, alliance == ALLIANCE_RED ? C_RED : C_BLUE, r);
    }
}

/* Paints almost nothing twice: filling is most of the work of a full frame. */
void background_draw(const view_t *view, uint8_t lights)
{
    static const area_t whole = { 0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM };
    const int16_t mid = FIELD_LENGTH / 2, half_line = FIELD_UNITS(1), rail = FIELD_UNITS(3), zone = FIELD_UNITS(156.6);
    const int left = view_screen_x(view, 0), right = view_screen_x(view, FIELD_LENGTH);
    const int top = view_screen_y(view, FIELD_WIDTH + rail), bottom = view_screen_y(view, -rail);

    scene_count = overhead_count = 0;
    scene_view = *view;
    scene_lights = lights;
    remember(whole, C_BG);
    if (top > VIEW_TOP)
        fill(C_BG, 0, VIEW_TOP, VIEW_WIDTH, top - VIEW_TOP);
    if (bottom < VIEW_BOTTOM)
        fill(C_BG, 0, bottom, VIEW_WIDTH, VIEW_BOTTOM - bottom);
    if (left > 0)
        fill(C_BG, 0, VIEW_TOP, left, VIEW_HEIGHT);
    if (right < VIEW_WIDTH)
        fill(C_BG, right, VIEW_TOP, VIEW_WIDTH - right, VIEW_HEIGHT);
    add_rect(view, C_MUTED, (field_rect_t){ 0, FIELD_WIDTH, FIELD_LENGTH, FIELD_WIDTH + rail }); /* guardrails */
    add_rect(view, C_MUTED, (field_rect_t){ 0, -rail, FIELD_LENGTH, 0 });
    add_rect(view, C_CARPET, (field_rect_t){ zone, 0, FIELD_LENGTH - zone, FIELD_WIDTH });
    add_rect(view, C_INK, (field_rect_t){ mid - half_line, 0, mid + half_line, FIELD_WIDTH });
    for (uint8_t i = 0; i < FIELD_ELEMENT_COUNT; i++) {
        add_element(view, &field_elements[i], ALLIANCE_BLUE);
        add_element(view, &field_elements[i], ALLIANCE_RED);
    }
    draw_openings(&whole);
}

bool background_is(const view_t *view, uint8_t lights)
{
    return scene_count && scene_lights == lights && scene_view.zoom == view->zoom &&
           scene_view.x == view->x && scene_view.y == view->y;
}

void background_restore(const area_t *area)
{
    const int16_t x0 = area->x0, y0 = area->y0, x1 = area->x1, y1 = area->y1;
    const part_t *part = scene + scene_count, *end = part;

    do { /* anything behind a part that covers it all is hidden. The first part covers the whole view */
        part--;
    } while (part->at.x0 > x0 || part->at.y0 > y0 || part->at.x1 < x1 || part->at.y1 < y1);
    for (; part < end; part++) {
        int16_t left = part->at.x0 > x0 ? part->at.x0 : x0, right = part->at.x1 < x1 ? part->at.x1 : x1;
        int16_t top = part->at.y0 > y0 ? part->at.y0 : y0, bottom = part->at.y1 < y1 ? part->at.y1 : y1;
        if (left < right && top < bottom) {
            gfx_SetColor(part->color);
            gfx_FillRectangle_NoClip(left, top, right - left, bottom - top);
        }
    }
    draw_openings(area);
}

void background_draw_overhead(void)
{
    for (const part_t *part = overhead; part < overhead + overhead_count; part++)
        fill(part->color, part->at.x0, part->at.y0, part->at.x1 - part->at.x0, part->at.y1 - part->at.y0);
}
