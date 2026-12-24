#include "render_field.h"

#include <graphx.h>
#include <string.h>

#include "render_parts.h"
#include "timing.h"

/* What each of the two frame buffers holds, so that a new frame only has to repaint what differs from it. */
typedef struct {
    bool field; /* the field is in this buffer, as described below */
    int view_x, view_y;
    uint8_t zoom, lights, label;
    area_t robot;
    uint16_t fuel_version;
    uint8_t tiles[FUEL_ROWS][FUEL_COLUMNS];
    uint8_t moving;
    int16_t moved[FUEL_MAX_MOVING][2];
    bars_t bars;
} frame_t;

static frame_t frames[2];
static uint8_t back; /* the one being drawn */

void render_field_reset(void)
{
    for (uint8_t i = 0; i < 2; i++)
        frames[i].field = frames[i].bars.drawn = false;
}

void render_field_begin(void)
{
    render_field_reset();
    fuel_begin();
}

/* Paints the background and the resting fuel again in one area. Everything else is drawn on top afterwards.
   Nothing outside the area changes, so areas may overlap and come in any order. */
static void repaint(const view_t *view, const fuel_t *fuel, area_t area)
{
    if (area.x0 < 0)
        area.x0 = 0;
    if (area.y0 < VIEW_TOP)
        area.y0 = VIEW_TOP;
    if (area.x1 > VIEW_WIDTH)
        area.x1 = VIEW_WIDTH;
    if (area.y1 > VIEW_BOTTOM)
        area.y1 = VIEW_BOTTOM;
    if (area.x0 >= area.x1 || area.y0 >= area.y1)
        return;
    /* graphx cannot be relied on to cut both sides off a sprite, so no area is smaller than one. Only slivers at the
       edge of the view are. */
    const uint8_t size = fuel_pixels(view->zoom);
    if (area.x1 - area.x0 < size) {
        if (area.x0 == 0)
            area.x1 = size;
        else
            area.x0 = area.x1 - size;
    }
    if (area.y1 - area.y0 < size) {
        if (area.y0 == VIEW_TOP)
            area.y1 = VIEW_TOP + size;
        else
            area.y0 = area.y1 - size;
    }
    gfx_SetClipRegion(area.x0, area.y0, area.x1, area.y1);
    background_restore(&area);
    fuel_draw_resting(view, fuel, &area);
}

/* Repaints the tiles that hold a different amount than when this buffer was drawn. */
static void repaint_tiles(const view_t *view, const fuel_t *fuel, const frame_t *frame)
{
    if (frame->fuel_version == fuel->version)
        return;
    for (uint8_t row = 0; row < FUEL_ROWS; row++) {
        const uint8_t *now = fuel->tiles[row], *old = frame->tiles[row];
        if (!memcmp(now, old, FUEL_COLUMNS))
            continue;
        for (uint8_t column = 0; column < FUEL_COLUMNS; column++) {
            uint8_t run = 0;
            while (column + run < FUEL_COLUMNS && now[column + run] != old[column + run])
                run++;
            if (run) {
                repaint(view, fuel, fuel_tiles_area(view, row, column, run));
                column += run; /* the one after the run has not changed */
            }
        }
    }
}

void render_field(const view_t *view, const sim_t *sim, uint8_t fps)
{
    static const area_t whole = { 0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM }, hopper_area = HOPPER_AREA;
    const match_t *match = &sim->match;
    const fuel_t *fuel = &sim->fuel;
    const hopper_t hopper = sim_hopper(sim);
    const uint8_t label = hopper | sim->robot.raised << 2;
    const uint8_t lights = hub_lights(match);
    const bool panel = match->phase == MATCH_READY || match->phase == MATCH_DONE;
    frame_t *frame = &frames[back];
    const bool changes_only = !panel && frame->field && frame->lights == lights && frame->zoom == view->zoom &&
                              frame->view_x == view->x && frame->view_y == view->y && background_is(view, lights);

    gfx_Wait(); /* the buffer may still be on the screen */
    timing_mark(TIME_WAIT);
    gfx_SetClipRegion(0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM);
    if (changes_only) {
        const uint8_t size = fuel_pixels(view->zoom);
        area_t used;
        if (robot_prepare(view, &sim->robot, &used))
            repaint(view, fuel, used);
        repaint(view, fuel, frame->robot);
        for (uint8_t i = 0; i < frame->moving; i++) {
            const int16_t x = frame->moved[i][0], y = frame->moved[i][1];
            repaint(view, fuel, (area_t){ x, y, x + size, y + size });
        }
        if (frame->label != label)
            repaint(view, fuel, hopper_area);
        timing_mark(TIME_FIELD);
        repaint_tiles(view, fuel, frame);
        gfx_SetClipRegion(0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM);
    } else {
        background_draw(view, lights);
        timing_mark(TIME_FIELD);
        fuel_draw_resting(view, fuel, &whole);
    }
    if (!changes_only || frame->fuel_version != fuel->version)
        memcpy(frame->tiles, fuel->tiles, sizeof frame->tiles);
    frame->field = !panel;
    frame->view_x = view->x;
    frame->view_y = view->y;
    frame->zoom = view->zoom;
    frame->lights = lights;
    frame->label = label;
    frame->fuel_version = fuel->version;
    frame->robot = robot_area(view, &sim->robot);

    frame->moving = fuel_draw_moving(view, fuel, false, frame->moved);
    timing_mark(TIME_FUEL);
    robot_draw(view, &sim->robot);
    background_draw_overhead();
    timing_mark(TIME_ROBOT);
    frame->moving += fuel_draw_moving(view, fuel, true, frame->moved + frame->moving);
    timing_mark(TIME_FUEL);
    gfx_SetClipRegion(0, 0, GFX_LCD_WIDTH, GFX_LCD_HEIGHT);

    hopper_draw(sim, hopper);
    bars_draw(&frame->bars, view, sim, fps);
    if (match->phase == MATCH_READY)
        panel_draw_start(sim->robot.spec);
    else if (match->phase == MATCH_DONE)
        panel_draw_result(sim);
    timing_mark(TIME_BARS);
    back ^= 1;
}
