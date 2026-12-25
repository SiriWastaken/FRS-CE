#include "render_parts.h"

#include <graphx.h>

#include "draw.h"

/* One ring per zoom level. A note is 14 in across with a 10 in hole: 6.7, 13.4 and 26.8 pixels. */
static const uint8_t sizes[] = { 7, 13, 27 };
static uint8_t sprites[2 + 7 * 7 + 2 + 13 * 13 + 2 + 27 * 27];
static gfx_sprite_t *rings[3];

void pieces_begin(void)
{
    uint8_t *pixel = sprites;
    for (uint8_t i = 0; i < 3; i++) {
        const int size = sizes[i], hole = size * 5 / 7;
        rings[i] = (gfx_sprite_t *)pixel;
        *pixel++ = size;
        *pixel++ = size;
        for (int y = 1 - size; y < size; y += 2)
            for (int x = 1 - size; x < size; x += 2) {
                const int r = x * x + y * y;
                *pixel++ = r <= size * size && r > hole * hole ? C_NOTE : C_CLEAR;
            }
    }
}

uint8_t pieces_pixels(uint8_t zoom)
{
    return sizes[zoom];
}

static area_t note_area(const view_t *view, int x, int y)
{
    const uint8_t size = sizes[view->zoom];
    const int left = view_screen_x(view, x) - size / 2, top = view_screen_y(view, y) - size / 2;
    return (area_t){ left, top, left + size, top + size };
}

void pieces_draw_resting(const view_t *view, const sim_t *sim, const area_t *area)
{
    for (const note_t *note = sim->notes.note; note < sim->notes.note + NOTES_MAX; note++) {
        if (note->state != NOTE_RESTING)
            continue;
        const area_t at = note_area(view, note->x >> 8, note->y >> 8);
        if (at.x0 < area->x1 && at.x1 > area->x0 && at.y0 < area->y1 && at.y1 > area->y0)
            gfx_TransparentSprite(rings[view->zoom], at.x0, at.y0);
    }
}

uint8_t pieces_draw_moving(const view_t *view, const sim_t *sim, bool flying, int16_t (*spots)[2])
{
    uint8_t count = 0;
    for (const note_t *note = sim->notes.note; note < sim->notes.note + NOTES_MAX; note++) {
        if (note->state <= NOTE_RESTING || (note->state >= NOTE_FLYING) != flying)
            continue;
        const area_t at = note_area(view, note->x >> 8, note->y >> 8);
        if (at.x0 >= VIEW_WIDTH || at.x1 <= 0 || at.y0 >= VIEW_BOTTOM || at.y1 <= VIEW_TOP)
            continue;
        gfx_TransparentSprite(rings[view->zoom], at.x0, at.y0);
        spots[count][0] = at.x0;
        spots[count++][1] = at.y0;
    }
    return count;
}

void pieces_remember(pieces_shown_t *shown, const sim_t *sim)
{
    for (uint8_t i = 0; i < NOTES_MAX; i++) {
        const note_t *note = &sim->notes.note[i];
        shown->note[i].resting = note->state == NOTE_RESTING;
        shown->note[i].x = note->x >> 8;
        shown->note[i].y = note->y >> 8;
    }
}

void pieces_changes(const pieces_shown_t *shown, const view_t *view, const sim_t *sim,
                    void (*changed)(const view_t *view, const sim_t *sim, area_t area))
{
    for (uint8_t i = 0; i < NOTES_MAX; i++) {
        const note_t *note = &sim->notes.note[i];
        const bool rests = note->state == NOTE_RESTING;
        const int x = note->x >> 8, y = note->y >> 8;
        if (rests == shown->note[i].resting && (!rests || (x == shown->note[i].x && y == shown->note[i].y)))
            continue;
        if (shown->note[i].resting)
            changed(view, sim, note_area(view, shown->note[i].x, shown->note[i].y));
        if (rests)
            changed(view, sim, note_area(view, x, y));
    }
}
