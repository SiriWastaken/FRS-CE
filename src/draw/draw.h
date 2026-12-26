#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>

/* Palette and shared drawing helpers for the render modules. */

enum {
    C_BG, C_SURFACE, C_LINE, C_INK, C_MUTED, C_GREEN, C_GOLD, C_RED, C_BLUE, C_DISC, C_METAL,
    C_CARPET, C_ZONE_BLUE, C_ZONE_RED, C_BUMP_BLUE, C_BUMP_RED, C_FUEL, C_NOTE, C_COUNT,
    C_CLEAR = 0xFF /* see-through in sprites. Never on the screen */
};

void draw_set_palette(void);
void fill(uint8_t color, int x, int y, int w, int h);
/* Fills a convex shape, in the clip region. gfx_FillTriangle divides twice on every line, which took a third of a frame. */
void fill_convex(uint8_t color, const int corners[][2], uint8_t count);
void panel(int x, int y, int w, int h);
void text(const char *s, int x, int y, uint8_t color, uint8_t sx, uint8_t sy);
void text_centered(const char *s, int cx, int y, uint8_t color, uint8_t sx, uint8_t sy);
void draw_footer(const char *hint);

#endif
