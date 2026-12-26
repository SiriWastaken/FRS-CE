#include "draw.h"

#include <graphx.h>
#include <limits.h>
#include <stdbool.h>
#include <string.h>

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

/* The whole part of a number times 256. Shifting one takes the eZ80 much longer than picking its bytes. */
static int whole(const int *x)
{
    int16_t high;
    memcpy(&high, (const char *)x + 1, sizeof high);
    return high;
}

void fill_convex(uint8_t color, const int corners[][2], uint8_t count)
{
    static int sides[2][GFX_LCD_HEIGHT]; /* where each line starts and ends, or the other way round, times 256 */
    gfx_region_t area = { INT_MAX, INT_MAX, INT_MIN, INT_MIN };
    int turning = 0; /* twice the area: its sign tells which way round the corners go */

    for (uint8_t i = 0; i < count; i++) {
        const int x = corners[i][0], y = corners[i][1];
        const int *next = corners[i + 1 < count ? i + 1 : 0];
        turning += (next[0] - x) * (y - corners[0][1]) - (x - corners[0][0]) * (next[1] - y);
        if (x < area.xmin) area.xmin = x;
        if (y < area.ymin) area.ymin = y;
        if (x >= area.xmax) area.xmax = x + 1;
        if (y >= area.ymax) area.ymax = y + 1;
    }
    gfx_SetColor(color);
    if (area.ymax - area.ymin == 1) {
        gfx_HorizLine(area.xmin, area.ymin, area.xmax - area.xmin);
        return;
    }
    const int xmin = area.xmin, xmax = area.xmax;
    if (!gfx_GetClipRegion(&area))
        return;
    const bool cut = area.xmin != xmin || area.xmax != xmax;
    /* Going round a convex shape, the edges that go down are on one side and those that go up on the other. */
    for (uint8_t i = 0; i < count; i++) {
        const int *top = corners[i], *bottom = corners[i + 1 < count ? i + 1 : 0];
        int *side = sides[0];
        if (top[1] == bottom[1])
            continue;
        if (top[1] > bottom[1]) {
            const int *swap = top;
            top = bottom;
            bottom = swap;
            side = sides[1];
        }
        const int height = bottom[1] - top[1], width = (bottom[0] - top[0]) * 256;
        const int slope = (width + (width < 0 ? -height : height) / 2) / height;
        const int last = bottom[1] < area.ymax ? bottom[1] : area.ymax - 1;
        int x = top[0] * 256 + 128, y = top[1];
        if (y < area.ymin) { /* the same x as without clipping, so that repainting a part never shows */
            x += (area.ymin - y) * slope;
            y = area.ymin;
        }
        if (y > last)
            continue;
        side += y;
        uint8_t lines = last - y + 1; /* counting down to zero is what the eZ80 is quick at */
        do {
            *side++ = x;
            x += slope;
        } while (--lines);
    }
    const int *left = sides[turning < 0] + area.ymin, *right = sides[turning >= 0] + area.ymin;
    uint8_t y = area.ymin, lines = area.ymax - area.ymin;
    do {
        int x0 = whole(left++), x1 = whole(right++);
        if (cut) {
            if (x0 < area.xmin)
                x0 = area.xmin;
            if (x1 >= area.xmax)
                x1 = area.xmax - 1;
        }
        const int length = x1 - x0 + 1;
        if (length > 0)
            gfx_HorizLine_NoClip(x0, y, length);
        y++;
    } while (--lines);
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
