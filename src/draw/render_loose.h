#ifndef RENDER_LOOSE_H
#define RENDER_LOOSE_H

#include <graphx.h>

#include "loose.h"
#include "render_parts.h"

/* Draws a loose_t. games/crescendo/draw_pieces.c shows how a game uses it. */

typedef enum { LOOSE_BALL, LOOSE_RING, LOOSE_BOX } loose_shape_t;

typedef struct { uint8_t shape, color; } loose_look_t;

typedef gfx_sprite_t *loose_sprites_t[3]; /* one kind, at each zoom */

/* Makes the pictures, once, in `pixels`. Each takes its width times its height, plus 2 bytes. `make check` stops if they
   need more than `size` bytes. */
void loose_begin(const piece_kind_t *kinds, const loose_look_t *looks, uint8_t count, loose_sprites_t *sprites,
                 uint8_t *pixels, unsigned size);

/* These do what the pieces_ functions in render_parts.h ask for. */
void loose_draw_resting(const loose_t *loose, const loose_sprites_t *sprites, const view_t *view, const area_t *area);
uint8_t loose_draw_moving(const loose_t *loose, const loose_sprites_t *sprites, const view_t *view, bool flying, area_t *spots);
void loose_remember(const loose_t *loose, loose_shown_t *shown);
void loose_changes(const loose_t *loose, const loose_sprites_t *sprites, const loose_shown_t *shown, const view_t *view,
                   const sim_t *sim, void (*changed)(const view_t *view, const sim_t *sim, area_t area));

#endif
