#include "render_field.h"

#include <graphx.h>
#include <stddef.h>

#include "draw.h"
#include "game.h"
#include "render_parts.h"
#include "timing.h"

/* What each of the two frame buffers holds, so that a new frame only has to repaint what differs from it. */
typedef struct {
    bool field; /* the field is in this buffer, as described below */
    int view_x, view_y;
    uint8_t zoom, lights;
    const char *note;
    area_t robot;
    pieces_shown_t pieces;
    uint8_t moving;
    int16_t moved[PIECES_MAX_MOVING][2];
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
    gfx_SetTransparentColor(C_CLEAR);
    pieces_begin();
}

/* Paints the background and the resting pieces again in one area. Everything else is drawn on top afterwards.
   Nothing outside the area changes, so areas may overlap and come in any order. */
static void repaint(const view_t *view, const sim_t *sim, area_t area)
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
    const uint8_t size = pieces_pixels(view->zoom);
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
    pieces_draw_resting(view, sim, &area);
}

void render_field(const view_t *view, const sim_t *sim, uint8_t fps)
{
    static const area_t whole = { 0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM }, note_area = NOTE_AREA;
    bool gold = false;
    const char *note = game_note(sim, &gold);
    const uint8_t lights = field_lights(sim);
    const bool panel = sim_waiting(sim);
    frame_t *frame = &frames[back];
    const bool changes_only = !panel && frame->field && frame->lights == lights && frame->zoom == view->zoom &&
                              frame->view_x == view->x && frame->view_y == view->y && background_is(view, lights);

    gfx_Wait(); /* the buffer may still be on the screen */
    timing_mark(TIME_WAIT);
    gfx_SetClipRegion(0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM);
    if (changes_only) {
        const uint8_t size = pieces_pixels(view->zoom);
        area_t used;
        if (robot_prepare(view, &sim->robot, &used))
            repaint(view, sim, used);
        repaint(view, sim, frame->robot);
        for (uint8_t i = 0; i < frame->moving; i++) {
            const int16_t x = frame->moved[i][0], y = frame->moved[i][1];
            repaint(view, sim, (area_t){ x, y, x + size, y + size });
        }
        if (frame->note != note)
            repaint(view, sim, note_area);
        timing_mark(TIME_FIELD);
        pieces_changes(&frame->pieces, view, sim, repaint);
        gfx_SetClipRegion(0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM);
    } else {
        background_draw(view, lights);
        timing_mark(TIME_FIELD);
        pieces_draw_resting(view, sim, &whole);
    }
    pieces_remember(&frame->pieces, sim);
    frame->field = !panel;
    frame->view_x = view->x;
    frame->view_y = view->y;
    frame->zoom = view->zoom;
    frame->lights = lights;
    frame->note = note;
    frame->robot = robot_area(view, &sim->robot);

    frame->moving = pieces_draw_moving(view, sim, false, frame->moved);
    timing_mark(TIME_PIECES);
    robot_draw(view, &sim->robot);
    background_draw_overhead();
    timing_mark(TIME_ROBOT);
    frame->moving += pieces_draw_moving(view, sim, true, frame->moved + frame->moving);
    timing_mark(TIME_PIECES);
    gfx_SetClipRegion(0, 0, GFX_LCD_WIDTH, GFX_LCD_HEIGHT);

    note_draw(note, gold);
    bars_draw(&frame->bars, view, sim, fps);
    if (sim_finished(sim))
        panel_draw_result(sim);
    else if (panel)
        panel_draw_start(sim->robot.spec);
    timing_mark(TIME_BARS);
    back ^= 1;
}
