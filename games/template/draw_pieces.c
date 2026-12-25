#include "render_parts.h"

/* This game has no pieces. games/crescendo/draw_pieces.c draws a few, games/rebuilt/draw_pieces.c hundreds. */

void pieces_begin(void)
{
}

uint8_t pieces_pixels(uint8_t zoom)
{
    (void)zoom;
    return 1;
}

void pieces_draw_resting(const view_t *view, const sim_t *sim, const area_t *area)
{
    (void)view, (void)sim, (void)area;
}

uint8_t pieces_draw_moving(const view_t *view, const sim_t *sim, bool flying, int16_t (*spots)[2])
{
    (void)view, (void)sim, (void)flying, (void)spots;
    return 0;
}

void pieces_remember(pieces_shown_t *shown, const sim_t *sim)
{
    (void)shown, (void)sim;
}

void pieces_changes(const pieces_shown_t *shown, const view_t *view, const sim_t *sim,
                    void (*changed)(const view_t *view, const sim_t *sim, area_t area))
{
    (void)shown, (void)view, (void)sim, (void)changed;
}
