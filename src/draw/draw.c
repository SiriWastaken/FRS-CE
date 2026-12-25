#include "draw.h"

#include <graphx.h>

#define MARGIN 14

/* Colours sampled from frsim.com. SURFACE and LINE are lighter than the originals (#071A1E, #0E262A),
   which are nearly the same as BG once reduced to the LCD's 5 bits per channel. */
static const uint16_t palette[C_COUNT] = {
    [C_BG]      = gfx_RGBTo1555(0x03, 0x12, 0x16),
    [C_SURFACE] = gfx_RGBTo1555(0x0C, 0x28, 0x30),
    [C_LINE]    = gfx_RGBTo1555(0x20, 0x48, 0x50),
    [C_INK]     = gfx_RGBTo1555(0xF6, 0xF2, 0xE7),
    [C_MUTED]   = gfx_RGBTo1555(0x78, 0x8E, 0x92),
    [C_GREEN]   = gfx_RGBTo1555(0x5D, 0xC4, 0x7E),
    [C_GOLD]    = gfx_RGBTo1555(0xF0, 0xC1, 0x3E),
    [C_RED]     = gfx_RGBTo1555(0xF1, 0x44, 0x45),
    [C_BLUE]    = gfx_RGBTo1555(0x28, 0x60, 0xE8),
    [C_DISC]    = gfx_RGBTo1555(0x10, 0x10, 0x10),
    [C_METAL]   = gfx_RGBTo1555(0xB6, 0xC8, 0xC9),
    /* Field colours, chosen for contrast on the LCD. */
    [C_CARPET]    = gfx_RGBTo1555(0x38, 0x40, 0x42),
    [C_ZONE_BLUE] = gfx_RGBTo1555(0x18, 0x28, 0x48),
    [C_ZONE_RED]  = gfx_RGBTo1555(0x48, 0x20, 0x28),
    [C_BUMP_BLUE] = gfx_RGBTo1555(0x18, 0x40, 0x98),
    [C_BUMP_RED]  = gfx_RGBTo1555(0x98, 0x28, 0x30),
    [C_FUEL]      = gfx_RGBTo1555(0xF8, 0xD8, 0x20),
    [C_NOTE]      = gfx_RGBTo1555(0xF8, 0x80, 0x10),
};

void draw_set_palette(void)
{
    gfx_SetPalette(palette, sizeof palette, 0);
}

void fill(uint8_t color, int x, int y, int w, int h)
{
    gfx_SetColor(color);
    gfx_FillRectangle(x, y, w, h);
}

void panel(int x, int y, int w, int h)
{
    fill(C_SURFACE, x, y, w, h);
    gfx_SetColor(C_LINE);
    gfx_Rectangle(x, y, w, h);
}

void text(const char *s, int x, int y, uint8_t color, uint8_t sx, uint8_t sy)
{
    gfx_SetTextFGColor(color);
    gfx_SetTextScale(sx, sy);
    gfx_PrintStringXY(s, x, y);
}

void text_centered(const char *s, int cx, int y, uint8_t color, uint8_t sx, uint8_t sy)
{
    gfx_SetTextScale(sx, sy);
    text(s, cx - (int)gfx_GetStringWidth(s) / 2, y, color, sx, sy);
}

void draw_footer(const char *hint)
{
    gfx_SetColor(C_LINE);
    gfx_HorizLine(0, 222, GFX_LCD_WIDTH);
    text(hint, MARGIN, 228, C_MUTED, 1, 1);
}
