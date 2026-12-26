/* Just enough of graphx to run the drawing code on a computer. Implemented in tests/test_render.c. */
#ifndef HOST_GRAPHX_H
#define HOST_GRAPHX_H

#include <stdint.h>

#define GFX_LCD_WIDTH 320
#define GFX_LCD_HEIGHT 240
#define gfx_RGBTo1555(r, g, b) ((uint16_t)((r) >> 3 << 10 | (g) >> 3 << 5 | (b) >> 3))

typedef struct { uint8_t width, height, data[]; } gfx_sprite_t, gfx_rletsprite_t;

typedef struct { int xmin, ymin, xmax, ymax; } gfx_region_t;

_Bool gfx_GetClipRegion(gfx_region_t *region);
void gfx_HorizLine_NoClip(int x, int y, int w);
void gfx_SetPalette(const void *palette, unsigned size, int offset);
void gfx_SetClipRegion(int x0, int y0, int x1, int y1);
void gfx_SetColor(uint8_t color);
void gfx_FillRectangle(int x, int y, int w, int h);
void gfx_FillRectangle_NoClip(int x, int y, int w, int h);
void gfx_Rectangle(int x, int y, int w, int h);
void gfx_HorizLine(int x, int y, int w);
void gfx_FillCircle(int x, int y, int radius);
void gfx_FillTriangle(int x0, int y0, int x1, int y1, int x2, int y2);
void gfx_SetTransparentColor(uint8_t color);
void gfx_TransparentSprite(const gfx_sprite_t *sprite, int x, int y);
#define gfx_TransparentSprite_NoClip gfx_TransparentSprite
gfx_rletsprite_t *gfx_ConvertToRLETSprite(const gfx_sprite_t *from, gfx_rletsprite_t *to);
void gfx_RLETSprite(const gfx_rletsprite_t *sprite, int x, int y);
gfx_sprite_t *gfx_GetSprite(gfx_sprite_t *sprite, int x, int y);
void gfx_SetTextFGColor(uint8_t color);
void gfx_SetTextScale(uint8_t w, uint8_t h);
unsigned gfx_GetStringWidth(const char *s);
void gfx_PrintStringXY(const char *s, int x, int y);
#define gfx_Wait() ((void)0)

#endif
