/* Frames that repaint only what changed must match frames drawn from scratch, pixel for pixel.
   The drawing code is built twice: as it is, and under other names (tests/host/scratch.h) with its memory wiped
   before every frame. */
#include "render_field.h"

#include <assert.h>
#include <graphx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "draw.h"
#include "render_parts.h"

#ifndef TEST_RARE /* a game's tests/render.h can define this to bring about what random driving seldom does */
#define TEST_RARE(sim)
#endif

void scratch_field(const view_t *view, const sim_t *sim, uint8_t fps);
void scratch_field_begin(void);
void scratch_field_reset(void);

typedef uint8_t buffer_t[GFX_LCD_HEIGHT][GFX_LCD_WIDTH];

static uint8_t (*screen)[GFX_LCD_WIDTH];
static uint8_t color, text_color, clear_color, text_w = 1, text_h = 1;
static sim_t sim;
static view_t view;
static int clip[4] = { 0, 0, GFX_LCD_WIDTH, GFX_LCD_HEIGHT };

static void dot(int x, int y, uint8_t c)
{
    if (x >= clip[0] && y >= clip[1] && x < clip[2] && y < clip[3])
        screen[y][x] = c;
}

void gfx_SetPalette(const void *palette, unsigned size, int offset) { (void)palette, (void)size, (void)offset; }
void gfx_SetClipRegion(int x0, int y0, int x1, int y1) { clip[0] = x0, clip[1] = y0, clip[2] = x1, clip[3] = y1; }
void gfx_SetColor(uint8_t c) { color = c; }
void gfx_SetTransparentColor(uint8_t c) { clear_color = c; }
void gfx_SetTextFGColor(uint8_t c) { text_color = c; }
void gfx_SetTextScale(uint8_t w, uint8_t h) { text_w = w, text_h = h; }
unsigned gfx_GetStringWidth(const char *s) { return strlen(s) * 6 * text_w; }

void gfx_FillRectangle(int x, int y, int w, int h)
{
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            dot(i, j, color);
}

void gfx_FillRectangle_NoClip(int x, int y, int w, int h)
{
    assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= GFX_LCD_WIDTH && y + h <= GFX_LCD_HEIGHT);
    gfx_FillRectangle(x, y, w, h);
}

void gfx_HorizLine(int x, int y, int w) { gfx_FillRectangle(x, y, w, 1); }

void gfx_Rectangle(int x, int y, int w, int h)
{
    gfx_FillRectangle(x, y, w, 1), gfx_FillRectangle(x, y + h - 1, w, 1);
    gfx_FillRectangle(x, y, 1, h), gfx_FillRectangle(x + w - 1, y, 1, h);
}

void gfx_FillCircle(int x, int y, int r)
{
    for (int j = -r; j <= r; j++)
        for (int i = -r; i <= r; i++)
            if (i * i + j * j <= r * r)
                dot(x + i, y + j, color);
}

static int side(int ax, int ay, int bx, int by, int x, int y) { return (bx - ax) * (y - ay) - (by - ay) * (x - ax); }
static int least(int a, int b, int c) { return a < b ? (a < c ? a : c) : b < c ? b : c; }

void gfx_FillTriangle(int ax, int ay, int bx, int by, int cx, int cy)
{
    for (int y = least(ay, by, cy); y <= -least(-ay, -by, -cy); y++)
        for (int x = least(ax, bx, cx); x <= -least(-ax, -bx, -cx); x++) {
            int p = side(ax, ay, bx, by, x, y), q = side(bx, by, cx, cy, x, y), r = side(cx, cy, ax, ay, x, y);
            if ((p >= 0 && q >= 0 && r >= 0) || (p <= 0 && q <= 0 && r <= 0))
                dot(x, y, color);
        }
}

void gfx_TransparentSprite(const gfx_sprite_t *sprite, int x, int y)
{
    if (sprite->width == pieces_pixels(view.zoom)) /* the real one misdraws a sprite in a smaller clip region */
        assert(clip[2] - clip[0] >= sprite->width && clip[3] - clip[1] >= sprite->height);
    for (int i = 0; i < sprite->width * sprite->height; i++)
        if (sprite->data[i] != clear_color)
            dot(x + i % sprite->width, y + i / sprite->width, sprite->data[i]);
}

gfx_sprite_t *gfx_GetSprite(gfx_sprite_t *sprite, int x, int y)
{
    assert(x >= 0 && y >= 0 && x + sprite->width <= GFX_LCD_WIDTH && y + sprite->height <= GFX_LCD_HEIGHT);
    for (int j = 0; j < sprite->height; j++)
        memcpy(sprite->data + j * sprite->width, &screen[y + j][x], sprite->width);
    return sprite;
}

/* No font here: a letter is a pattern that depends on its code. */
void gfx_PrintStringXY(const char *s, int x, int y)
{
    for (; *s; s++, x += 6 * text_w)
        for (int i = 0; i < 40; i++)
            if ((unsigned)*s * 2654435761u >> (i % 32) & 1)
                for (int j = 0; j < text_w * text_h; j++)
                    dot(x + i % 5 * text_w + j % text_w, y + i / 5 * text_h + j / text_w, text_color);
}

static long frame_count;

/* Draws one frame both ways. The calculator shows two buffers in turn, so each keeps the frame before last. */
static void check_frame(uint8_t fps)
{
    static buffer_t shown[2], scratch;
    static uint8_t turn;

    view_follow(&view, sim.robot.body.x >> 8, sim.robot.body.y >> 8);
    screen = shown[turn];
    render_field(&view, &sim, fps);
    screen = scratch;
    memset(scratch, C_RED, sizeof scratch); /* so anything left unpainted shows */
    scratch_field_reset();
    scratch_field(&view, &sim, fps);
    for (int i = 0; i < GFX_LCD_WIDTH * GFX_LCD_HEIGHT; i++)
        if (shown[turn][0][i] != scratch[0][i]) {
            printf("frame %ld (%s, zoom %d) differs at %d,%d\n", frame_count, sim.robot.spec->team, view.zoom, i % 320, i / 320);
            assert(false);
        }
    turn ^= 1;
    frame_count++;
    for (int i = 0; i < GFX_LCD_WIDTH * GFX_LCD_HEIGHT; i++)
        assert(scratch[0][i] < C_COUNT);
    if (rand() % 400 == 0) { /* a menu was opened */
        memset(shown, C_GOLD, sizeof shown);
        render_field_reset();
    }
}

int main(void)
{
    srand(1);
    render_field_begin();
    scratch_field_begin();
    for (int game = 0; game < ROBOT_COUNT * (ROBOT_COUNT <= 8 ? 2 : 1); game += ROBOT_COUNT <= 8 ? 1 : 2) { /* few robots: each on both sides */
        drive_t drive = { 0 };
        uint8_t fps = 0;
        view_reset(&view);
        sim_reset(&sim, ROBOT_COUNT <= 8 ? game / ROBOT_COUNT : game / 2 & 1, &robots[game % ROBOT_COUNT]);
        check_frame(fps);
        sim_start(&sim);
        while (!sim_finished(&sim)) {
            if (rand() % 25 == 0)
                drive = (drive_t){ rand() % 3 - 1, rand() % 3 - 1, rand() % 3 - 1, rand() % 2 };
            for (int i = rand() % 4; i >= 0; i--)
                sim_step(&sim, &drive);
            if (rand() % 40 == 0) {
                TEST_RARE(&sim);
                sim_special(&sim);
            }
            if (rand() % (view.zoom ? 40 : 400) == 0)
                view_zoom(&view);
            if (view.zoom == 0 && rand() % 200 == 0) { /* away and back in one frame: this buffer still matches, but the background list does not */
                view_zoom(&view);
                check_frame(fps);
                view_zoom(&view);
                view_zoom(&view);
            }
            if (rand() % 16 == 0)
                fps = rand() % 40;
            check_frame(fps);
        }
        check_frame(fps);
        check_frame(fps);
    }
    printf("render tests passed: %ld frames\n", frame_count);
    return 0;
}
