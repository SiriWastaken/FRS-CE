#include "render_parts.h"

#include <assert.h>
#include <graphx.h>

#include "draw.h"
#include "field.h"

/* The background is remembered as a list of rectangles, back to front, and painted again wherever something
   was drawn on top of it. Triangles lie on top of all rectangles. What does not fit in these lists is not drawn;
   `make check` stops if a game needs more. */
#define MAX_RECTANGLES 48
#define MAX_TRIANGLES 32
#define MAX_OVERHEAD 6

typedef struct { area_t at; uint8_t color; } part_t;
typedef struct { area_t at; int16_t x[3], y[3]; uint8_t color; } triangle_t;

static part_t scene[MAX_RECTANGLES], overhead[MAX_OVERHEAD];
static triangle_t triangles[MAX_TRIANGLES];
static uint8_t scene_count, overhead_count, triangle_count;
static view_t scene_view;
static uint8_t scene_lights;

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
    assert(scene_count < MAX_RECTANGLES);
    if (scene_count < MAX_RECTANGLES)
        scene[scene_count++] = (part_t){ area, color };
}

void background_add(const view_t *view, uint8_t color, field_rect_t r)
{
    const area_t area = to_pixels(view, r);
    if (!in_view(&area))
        return;
    remember(area, color);
    fill(color, area.x0, area.y0, area.x1 - area.x0, area.y1 - area.y0);
}

void background_add_overhead(const view_t *view, uint8_t color, field_rect_t r)
{
    const area_t area = to_pixels(view, r);
    assert(overhead_count < MAX_OVERHEAD || !in_view(&area));
    if (in_view(&area) && overhead_count < MAX_OVERHEAD)
        overhead[overhead_count++] = (part_t){ area, color };
}

void background_add_triangle(const view_t *view, uint8_t color, int points[3][2])
{
    triangle_t t = { .at = { INT16_MAX, INT16_MAX, INT16_MIN, INT16_MIN }, .color = color };
    for (uint8_t i = 0; i < 3; i++) {
        const int16_t x = view_screen_x(view, points[i][0]), y = view_screen_y(view, points[i][1]);
        t.x[i] = x;
        t.y[i] = y;
        if (x < t.at.x0) t.at.x0 = x;
        if (y < t.at.y0) t.at.y0 = y;
        if (x >= t.at.x1) t.at.x1 = x + 1;
        if (y >= t.at.y1) t.at.y1 = y + 1;
    }
    assert(triangle_count < MAX_TRIANGLES || !in_view(&t.at));
    if (in_view(&t.at) && triangle_count < MAX_TRIANGLES)
        triangles[triangle_count++] = t;
}

static void draw_triangles(const area_t *area)
{
    for (const triangle_t *t = triangles; t < triangles + triangle_count; t++) {
        if (t->at.x0 >= area->x1 || t->at.x1 <= area->x0 || t->at.y0 >= area->y1 || t->at.y1 <= area->y0)
            continue;
        gfx_SetColor(t->color);
        gfx_FillTriangle(t->x[0], t->y[0], t->x[1], t->y[1], t->x[2], t->y[2]);
    }
}

void background_draw(const view_t *view, uint8_t lights)
{
    static const area_t whole = { 0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM };
    const int16_t rail = FIELD_UNITS(3);
    const int left = view_screen_x(view, 0), right = view_screen_x(view, FIELD_LENGTH);
    const int top = view_screen_y(view, FIELD_WIDTH + rail), bottom = view_screen_y(view, -rail);

    scene_count = overhead_count = triangle_count = 0;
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
    background_add(view, C_MUTED, (field_rect_t){ 0, FIELD_WIDTH, FIELD_LENGTH, FIELD_WIDTH + rail }); /* guardrails */
    background_add(view, C_MUTED, (field_rect_t){ 0, -rail, FIELD_LENGTH, 0 });
    field_draw(view, lights);
    draw_triangles(&whole);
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
    draw_triangles(area);
}

void background_draw_overhead(void)
{
    for (const part_t *part = overhead; part < overhead + overhead_count; part++)
        fill(part->color, part->at.x0, part->at.y0, part->at.x1 - part->at.x0, part->at.y1 - part->at.y0);
}
