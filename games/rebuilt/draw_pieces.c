#include "render_parts.h"

#include <graphx.h>
#include <string.h>

#include "draw.h"

/* One round sprite per zoom level. Fuel is 5.91 in across: 2.8, 5.7 and 11.3 pixels. */
static const uint8_t fuel_size[] = { 3, 6, 11 };
static uint8_t fuel_sprites[3][2 + 11 * 11];

/* Where the tiles begin at the zoom they were worked out for, in pixels from the field origin. */
static int16_t column_edge[FUEL_COLUMNS + 1], row_edge[FUEL_ROWS + 1];
static uint8_t edge_zoom = 0xFF;

void pieces_begin(void)
{
    gfx_SetTransparentColor(C_CLEAR);
    for (uint8_t i = 0; i < 3; i++) {
        uint8_t size = fuel_size[i], *pixel = fuel_sprites[i];
        *pixel++ = size;
        *pixel++ = size;
        for (int y = 1 - size; y < size; y += 2)
            for (int x = 1 - size; x < size; x += 2)
                *pixel++ = x * x + y * y <= size * size ? C_FUEL : C_CLEAR;
    }
}

uint8_t pieces_pixels(uint8_t zoom)
{
    return fuel_size[zoom];
}

static void find_edges(const view_t *view)
{
    if (edge_zoom == view->zoom)
        return;
    edge_zoom = view->zoom;
    for (uint8_t i = 0; i <= FUEL_COLUMNS; i++)
        column_edge[i] = view_pixels(view, fuel_tile_x(i));
    for (uint8_t i = 0; i <= FUEL_ROWS; i++)
        row_edge[i] = view_pixels(view, fuel_tile_y(i));
}

/* The tile that holds a pixel, or the nearest one. */
static uint8_t tile_at(const int16_t *edge, uint8_t count, int pixel)
{
    if (pixel <= edge[0])
        return 0;
    /* A tile is 5.74 pixels at 1x. This guess is never too high, and at most two tiles too low. */
    unsigned guess = ((unsigned)(pixel - edge[0]) >> edge_zoom) * 11 >> 6;
    if (guess >= count)
        return count - 1;
    while (guess < count - 1u && edge[guess + 1] <= pixel)
        guess++;
    return guess;
}

static area_t tiles_area(const view_t *view, uint8_t row, uint8_t column, uint8_t count)
{
    find_edges(view);
    return (area_t){ column_edge[column] - view->left, view->top - row_edge[row + 1],
                     column_edge[column + count] - view->left, view->top - row_edge[row] };
}

/* One or two fuel in a tile are drawn as they are. More fill it, and full tiles side by side are one rectangle. */
void pieces_draw_resting(const view_t *view, const sim_t *sim, const area_t *area)
{
    const fuel_t *fuel = &sim->fuel;
    const uint8_t size = fuel_size[view->zoom];
    const gfx_sprite_t *sprite = (const gfx_sprite_t *)fuel_sprites[view->zoom];

    find_edges(view);
    const uint8_t column0 = tile_at(column_edge, FUEL_COLUMNS, area->x0 + view->left);
    const uint8_t column1 = tile_at(column_edge, FUEL_COLUMNS, area->x1 - 1 + view->left);
    const uint8_t row0 = tile_at(row_edge, FUEL_ROWS, view->top - area->y1), row1 = tile_at(row_edge, FUEL_ROWS, view->top - area->y0);
    gfx_SetColor(C_FUEL);
    for (uint8_t row = row0; row <= row1; row++) {
        const uint8_t *tiles = fuel->tiles[row];
        for (uint8_t column = column0; column <= column1; column++) {
            const uint8_t count = tiles[column];
            if (!count || count == FUEL_BLOCKED)
                continue;
            uint8_t run = 1;
            if (count >= 3)
                while (column + run <= column1 && tiles[column + run] >= 3 && tiles[column + run] != FUEL_BLOCKED)
                    run++;
            const area_t at = tiles_area(view, row, column, run);
            if (count >= 3) {
                gfx_FillRectangle(at.x0, at.y0, at.x1 - at.x0, at.y1 - at.y0);
                column += run - 1;
            } else if (count == 2) {
                gfx_TransparentSprite(sprite, at.x0, at.y0);
                gfx_TransparentSprite(sprite, at.x1 - size, at.y1 - size);
            } else {
                gfx_TransparentSprite(sprite, (at.x0 + at.x1 - size) >> 1, (at.y0 + at.y1 - size) >> 1);
            }
        }
    }
}

uint8_t pieces_draw_moving(const view_t *view, const sim_t *sim, bool flying, int16_t (*spots)[2])
{
    const fuel_t *fuel = &sim->fuel;
    const uint8_t size = fuel_size[view->zoom];
    const gfx_sprite_t *sprite = (const gfx_sprite_t *)fuel_sprites[view->zoom];
    uint8_t count = 0;

    for (uint8_t i = 0; i < fuel->moving_count; i++) {
        const fuel_moving_t *ball = &fuel->moving[i];
        if ((ball->flight != 0) != flying)
            continue;
        const int x = view_screen_x(view, ball->x >> 8) - size / 2, y = view_screen_y(view, ball->y >> 8) - size / 2;
        if (x <= -size || x >= VIEW_WIDTH || y <= VIEW_TOP - size || y >= VIEW_BOTTOM)
            continue;
        if (x >= 0 && x <= VIEW_WIDTH - size && y >= VIEW_TOP && y <= VIEW_BOTTOM - size)
            gfx_TransparentSprite_NoClip(sprite, x, y); /* faster, and nearly always possible */
        else
            gfx_TransparentSprite(sprite, x, y);
        spots[count][0] = x;
        spots[count++][1] = y;
    }
    return count;
}

void pieces_remember(pieces_shown_t *shown, const sim_t *sim)
{
    shown->version = sim->fuel.version;
    memcpy(shown->tiles, sim->fuel.tiles, sizeof shown->tiles);
}

/* Tiles that changed side by side are one area. */
void pieces_changes(const pieces_shown_t *shown, const view_t *view, const sim_t *sim,
                    void (*changed)(const view_t *view, const sim_t *sim, area_t area))
{
    if (shown->version == sim->fuel.version)
        return;
    for (uint8_t row = 0; row < FUEL_ROWS; row++) {
        const uint8_t *now = sim->fuel.tiles[row], *old = shown->tiles[row];
        if (!memcmp(now, old, FUEL_COLUMNS))
            continue;
        for (uint8_t column = 0; column < FUEL_COLUMNS; column++) {
            uint8_t run = 0;
            while (column + run < FUEL_COLUMNS && now[column + run] != old[column + run])
                run++;
            if (run) {
                changed(view, sim, tiles_area(view, row, column, run));
                column += run; /* the one after the run has not changed */
            }
        }
    }
}
