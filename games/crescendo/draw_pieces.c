#include "render_loose.h"

#include "draw.h"

static const loose_look_t looks[1] = { { LOOSE_RING, C_NOTE } };
static uint8_t pixels[953]; /* 7, 13 and 27 square */
static loose_sprites_t rings[1];

/* The notes, without the const: these functions only read them. */
static loose_t loose_of(const sim_t *sim)
{
    return notes_loose((notes_t *)&sim->notes);
}

void pieces_begin(void)
{
    loose_begin(note_kinds, looks, 1, rings, pixels, sizeof pixels);
}

uint8_t pieces_pixels(uint8_t zoom)
{
    return rings[0][zoom]->width;
}

void pieces_draw_resting(const view_t *view, const sim_t *sim, const area_t *area)
{
    const loose_t notes = loose_of(sim);
    loose_draw_resting(&notes, rings, view, area);
}

uint8_t pieces_draw_moving(const view_t *view, const sim_t *sim, bool flying, area_t *spots)
{
    const loose_t notes = loose_of(sim);
    return loose_draw_moving(&notes, rings, view, flying, spots);
}

void pieces_remember(pieces_shown_t *shown, const sim_t *sim)
{
    const loose_t notes = loose_of(sim);
    loose_remember(&notes, shown->note);
}

void pieces_changes(const pieces_shown_t *shown, const view_t *view, const sim_t *sim,
                    void (*changed)(const view_t *view, const sim_t *sim, area_t area))
{
    const loose_t notes = loose_of(sim);
    loose_changes(&notes, rings, shown->note, view, sim, changed);
}
