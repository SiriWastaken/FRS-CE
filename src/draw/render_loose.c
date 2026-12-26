#include "render_loose.h"

#include <assert.h>

#include "draw.h"
#include "render_parts.h"

static bool covers(uint8_t shape, int size, int x, int y)
{
    const int r = x * x + y * y, hole = size * 5 / 7;
    return shape == LOOSE_BOX || (r <= size * size && (shape == LOOSE_BALL || r > hole * hole));
}

void loose_begin(const piece_kind_t *kinds, const loose_look_t *looks, uint8_t count, loose_sprites_t *sprites,
                 uint8_t *pixels, unsigned size)
{
    const uint8_t *end = pixels + size;

    for (uint8_t kind = 0; kind < count; kind++)
        for (uint8_t zoom = 0; zoom <= VIEW_ZOOM_MAX; zoom++) {
            const view_t view = { .zoom = zoom };
            const int side = view_length(&view, 2 * kinds[kind].radius);
            assert(pixels + 2 + side * side <= end);
            sprites[kind][zoom] = (gfx_sprite_t *)pixels;
            *pixels++ = side;
            *pixels++ = side;
            for (int y = 1 - side; y < side; y += 2)
                for (int x = 1 - side; x < side; x += 2)
                    *pixels++ = covers(looks[kind].shape, side, x, y) ? looks[kind].color : C_CLEAR;
        }
    (void)end;
}

static area_t piece_area(const view_t *view, const loose_sprites_t *sprites, uint8_t kind, int x, int y)
{
    const uint8_t size = sprites[kind][view->zoom]->width;
    const int left = view_screen_x(view, x) - size / 2, top = view_screen_y(view, y) - size / 2;
    return (area_t){ left, top, left + size, top + size };
}

/* A pixel's distance from the field origin in position units, about one unit too far out. */
static int to_position(const view_t *view, int pixels)
{
    return pixels * 4096 / (VIEW_SCALE << view->zoom) * 256;
}

void loose_draw_resting(const loose_t *loose, const loose_sprites_t *sprites, const view_t *view, const area_t *area)
{
    /* Most pieces are elsewhere. Comparing positions rules those out without working out their pixels. */
    const int side = pieces_pixels(view->zoom) + 2;
    const int x0 = to_position(view, view->left + area->x0 - side), x1 = to_position(view, view->left + area->x1 + side);
    const int y0 = to_position(view, view->top - area->y1 - side), y1 = to_position(view, view->top - area->y0 + side);

    for (const piece_t *piece = loose->piece; piece < loose->piece + loose->count; piece++) {
        if (piece->state != PIECE_RESTING || piece->x < x0 || piece->x > x1 || piece->y < y0 || piece->y > y1)
            continue;
        const area_t at = piece_area(view, sprites, piece->kind, piece->x >> 8, piece->y >> 8);
        if (at.x0 < area->x1 && at.x1 > area->x0 && at.y0 < area->y1 && at.y1 > area->y0)
            gfx_TransparentSprite(sprites[piece->kind][view->zoom], at.x0, at.y0);
    }
}

uint8_t loose_draw_moving(const loose_t *loose, const loose_sprites_t *sprites, const view_t *view, bool flying, area_t *spots)
{
    uint8_t count = 0;
    for (const piece_t *piece = loose->piece; piece < loose->piece + loose->count; piece++) {
        if (piece->state <= PIECE_RESTING || (piece->state >= PIECE_CARRIED) != flying)
            continue;
        const area_t at = piece_area(view, sprites, piece->kind, piece->x >> 8, piece->y >> 8);
        if (at.x0 >= VIEW_WIDTH || at.x1 <= 0 || at.y0 >= VIEW_BOTTOM || at.y1 <= VIEW_TOP)
            continue;
        gfx_TransparentSprite(sprites[piece->kind][view->zoom], at.x0, at.y0);
        spots[count++] = at;
    }
    return count;
}

void loose_remember(const loose_t *loose, loose_shown_t *shown)
{
    for (const piece_t *piece = loose->piece; piece < loose->piece + loose->count; piece++)
        *shown++ = (loose_shown_t){ piece->state == PIECE_RESTING, piece->kind, piece->x >> 8, piece->y >> 8 };
}

void loose_changes(const loose_t *loose, const loose_sprites_t *sprites, const loose_shown_t *shown, const view_t *view,
                   const sim_t *sim, void (*changed)(const view_t *view, const sim_t *sim, area_t area))
{
    for (const piece_t *piece = loose->piece; piece < loose->piece + loose->count; piece++, shown++) {
        const bool rests = piece->state == PIECE_RESTING;
        const int x = piece->x >> 8, y = piece->y >> 8;
        if (rests == shown->resting && (!rests || (x == shown->x && y == shown->y && piece->kind == shown->kind)))
            continue;
        if (shown->resting)
            changed(view, sim, piece_area(view, sprites, shown->kind, shown->x, shown->y));
        if (rests)
            changed(view, sim, piece_area(view, sprites, piece->kind, x, y));
    }
}
