#include "render_parts.h"

/* This game has no pieces. games/sandbox draws several kinds, games/rebuilt hundreds of one. */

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

uint8_t pieces_draw_moving(const view_t *view, const sim_t *sim, bool flying, area_t *spots)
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
