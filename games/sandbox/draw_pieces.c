#include "render_loose.h"

#include "draw.h"

static const loose_look_t looks[KIND_COUNT] = {
    [KIND_BALL] = { LOOSE_BALL, C_FUEL }, [KIND_RING] = { LOOSE_RING, C_NOTE }, [KIND_GOAL] = { LOOSE_BOX, C_METAL },
};
static uint8_t pixels[1342]; /* 4 and 8, 9 and 18, 13 and 26 square */
static loose_sprites_t sprites[KIND_COUNT];

void pieces_begin(void)
{
    loose_begin(piece_kinds, looks, KIND_COUNT, sprites, pixels, sizeof pixels);
}

uint8_t pieces_pixels(uint8_t zoom)
{
    return sprites[KIND_GOAL][zoom]->width;
}

void pieces_draw_resting(const view_t *view, const sim_t *sim, const area_t *area)
{
    const loose_t loose = sim_loose(sim);
    loose_draw_resting(&loose, sprites, view, area);
}

uint8_t pieces_draw_moving(const view_t *view, const sim_t *sim, bool flying, area_t *spots)
{
    const loose_t loose = sim_loose(sim);
    return loose_draw_moving(&loose, sprites, view, flying, spots);
}

void pieces_remember(pieces_shown_t *shown, const sim_t *sim)
{
    const loose_t loose = sim_loose(sim);
    loose_remember(&loose, shown->piece);
}

void pieces_changes(const pieces_shown_t *shown, const view_t *view, const sim_t *sim,
                    void (*changed)(const view_t *view, const sim_t *sim, area_t area))
{
    const loose_t loose = sim_loose(sim);
    loose_changes(&loose, sprites, shown->piece, view, sim, changed);
}
