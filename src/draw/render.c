#include "render.h"

#include <graphx.h>
#include <ti/sprintf.h>

#include "draw.h"
#include "render_field.h"
#include "timing.h"

#define VERSION "v0.9"
#define MARGIN 14

/* FRS wordmark, 58x16, with the red triangle in the counter of the R. */
static void draw_logo(int x, int y)
{
    /* F */
    fill(C_INK, x, y, 18, 4);
    fill(C_INK, x, y, 5, 16);
    fill(C_INK, x, y + 7, 15, 4);
    /* R */
    x += 20;
    fill(C_INK, x, y, 17, 4);
    fill(C_INK, x, y, 4, 16);
    fill(C_INK, x + 14, y, 4, 10);
    gfx_FillTriangle(x + 8, y + 9, x + 13, y + 9, x + 17, y + 15);
    gfx_FillTriangle(x + 8, y + 9, x + 12, y + 15, x + 17, y + 15);
    gfx_SetColor(C_RED);
    gfx_FillTriangle(x + 5, y + 4, x + 5, y + 12, x + 12, y + 8);
    /* S */
    x += 20;
    fill(C_INK, x, y, 18, 4);
    fill(C_INK, x, y, 5, 10);
    fill(C_INK, x, y + 6, 18, 4);
    fill(C_INK, x + 13, y + 6, 5, 10);
    fill(C_INK, x, y + 12, 18, 4);
}

static void draw_header(void)
{
    gfx_FillScreen(C_BG);
    draw_logo(MARGIN, 10);
    text(VERSION, 278, 15, C_MUTED, 1, 1);
}

/* Top-down robot on the gold-ringed disc. */
static void draw_robot(int cx, int cy, alliance_t alliance)
{
    gfx_SetColor(C_GOLD);
    gfx_FillCircle(cx, cy, 44);
    gfx_SetColor(C_DISC);
    gfx_FillCircle(cx, cy, 42);

    fill(alliance == ALLIANCE_RED ? C_RED : C_BLUE, cx - 27, cy - 27, 54, 54); /* bumpers */
    fill(C_BG, cx - 20, cy - 20, 40, 40);                                     /* frame */
    fill(C_METAL, cx - 17, cy - 17, 34, 4);                                   /* intake roller */
    for (int x = cx - 17; x <= cx + 14; x += 10)
        fill(C_LINE, x, cy - 10, 3, 27);                                      /* hopper floor */
    gfx_SetColor(C_METAL);
    gfx_FillCircle(cx, cy + 5, 9);                                            /* turret */
    fill(C_INK, cx - 2, cy - 8, 5, 13);                                       /* shooter */
}

static void draw_home(const app_t *app)
{
    draw_header();
    text("2026 season", MARGIN, 40, C_METAL, 1, 1);
    text("REBUILT", MARGIN, 52, C_INK, 4, 6);

    for (uint8_t i = 0; i < HOME_ITEM_COUNT; i++) {
        int y = 110 + i * 27;
        bool selected = i == app->selected;
        if (selected) {
            fill(C_SURFACE, MARGIN, y, 194, 26);
            fill(C_GREEN, MARGIN, y, 3, 26);
        }
        text(home_items[i].label, MARGIN + 10, y + 3, selected ? C_INK : C_MUTED, 2, 3);
    }
    draw_robot(262, 164, app->alliance);
    draw_footer("Up/Down: Move   Enter: Select   Clear: Exit");
}

static void stat_row(uint8_t row, const char *label, const char *value)
{
    int y = 64 + row * 13;
    text(label, 104, y, C_METAL, 1, 1);
    text(value, 216, y, C_INK, 1, 1);
}

/* The list on the left scrolls to keep the chosen robot in view. Its stats are on the right. */
static void draw_robots(const app_t *app)
{
    const uint8_t visible = ROBOT_COUNT < 8 ? ROBOT_COUNT : 8;
    const robot_spec_t *spec = &robots[app->robot];
    char value[24];

    uint8_t first = app->robot < visible / 2 ? 0 : app->robot - visible / 2;
    if (first > ROBOT_COUNT - visible)
        first = ROBOT_COUNT - visible;

    draw_header();
    text("SELECT ROBOT", 84, 10, C_INK, 2, 2);
    for (uint8_t i = 0; i < visible; i++) {
        int y = 58 + i * 19;
        bool selected = first + i == app->robot;
        if (selected) {
            fill(C_SURFACE, MARGIN, y, 74, 18);
            fill(C_GREEN, MARGIN, y, 3, 18);
        }
        text(robots[first + i].team, MARGIN + 8, y + 2, selected ? C_INK : C_MUTED, 2, 2);
    }

    text(spec->name, 94, 34, C_GOLD, 1, 1);
    text(spec->robot, 94, 46, C_METAL, 1, 1);
    panel(94, 58, 212, 152);
    boot_sprintf(value, "%u.%u ft/s", spec->speed / 10u, spec->speed % 10u);
    stat_row(0, "Speed", value);
    boot_sprintf(value, "%u ft/s2", (unsigned)spec->accel);
    stat_row(1, "Acceleration", value);
    boot_sprintf(value, "%u lb", (unsigned)spec->push);
    stat_row(2, "Push", value);
    boot_sprintf(value, "%u /s", (unsigned)spec->fire_rate);
    stat_row(3, "Fire rate", value);
    boot_sprintf(value, "%u /s", (unsigned)spec->intake_rate);
    stat_row(4, "Intake", value);
    if (spec->hopper)
        boot_sprintf(value, "%u-%u fuel", (unsigned)(spec->capacity - spec->hopper), (unsigned)spec->capacity);
    else
        boot_sprintf(value, "%u fuel", (unsigned)spec->capacity);
    stat_row(5, "Capacity", value);
    boot_sprintf(value, "%u%%", (unsigned)spec->moving_hits);
    stat_row(6, "Shoot on move", value);
    boot_sprintf(value, "%s%s", spec->turrets ? "Turret" : "Chassis", spec->guesses & GUESS_AIM ? " *" : "");
    stat_row(7, "Aims with", value);
    boot_sprintf(value, "%u ft%s", (unsigned)spec->pass_range, spec->guesses & GUESS_PASS ? " *" : "");
    stat_row(8, "Pass range", value);
    boot_sprintf(value, "%u x %u in%s", (unsigned)spec->length, (unsigned)spec->width, spec->guesses & GUESS_SIZE ? " *" : "");
    stat_row(9, "Size", value);
    boot_sprintf(value, "%s%s", spec->tall ? "Too tall" : spec->hopper ? "Hopper down" : "Fits", spec->guesses & GUESS_TRENCH ? " *" : "");
    stat_row(10, "Trench", value);
    draw_footer("Up/Down: Robot  Enter: Play     * = estimate");
}

static void toggle_option(const char *label, int x, int y, bool on, uint8_t color)
{
    if (on)
        fill(color, x, y, 44, 20);
    text_centered(label, x + 22, y + 6, on ? C_INK : C_MUTED, 1, 1);
}

static void draw_settings(const app_t *app)
{
    draw_header();
    text_centered("SETTINGS", GFX_LCD_WIDTH / 2, 44, C_INK, 3, 4);
    text("Robot", MARGIN, 92, C_METAL, 1, 1);
    panel(MARGIN, 104, GFX_LCD_WIDTH - 2 * MARGIN, 36);
    text("Alliance", MARGIN + 10, 118, C_INK, 1, 1);
    panel(204, 110, 94, 24);
    toggle_option("Blue", 206, 112, app->alliance == ALLIANCE_BLUE, C_BLUE);
    toggle_option("Red", 252, 112, app->alliance == ALLIANCE_RED, C_RED);
    draw_footer("Left/Right: Change   Clear: Back");
}

static void draw_about(void)
{
    static const char *const lines[] = {
        "FRS-CE " VERSION " for the TI-84 Plus CE",
        "A native, offline take on the FRS",
        "Simulator (frsim.com) for the 2026",
        "FRC game, REBUILT.",
        "Unofficial. Built with the CE C",
        "toolchain.",
    };

    draw_header();
    text_centered("ABOUT", GFX_LCD_WIDTH / 2, 44, C_INK, 3, 4);
    panel(MARGIN, 90, GFX_LCD_WIDTH - 2 * MARGIN, 116);
    for (uint8_t i = 0; i < sizeof lines / sizeof *lines; i++)
        text(lines[i], MARGIN + 10, 102 + i * 16, i ? C_METAL : C_INK, 1, 1);
    draw_footer("Enter: Timings   Clear: Back");
}

/* Average milliseconds of each part of a frame since the program started, at each zoom. */
static void draw_timing(void)
{
    static const char *const labels[TIME_PARTS] = { "Physics", "Screen wait", "Field", "Fuel", "Robot, overhead", "Bars" };
    static const char *const zooms[] = { "1x", "2x", "4x" };
    char value[16];

    draw_header();
    text("TIMINGS, ms", 90, 10, C_INK, 2, 2);
    panel(MARGIN, 40, GFX_LCD_WIDTH - 2 * MARGIN, 172);
    for (uint8_t i = 0; i < TIME_PARTS; i++)
        text(labels[i], MARGIN + 10, 68 + i * 16, C_METAL, 1, 1);
    text("Total", MARGIN + 10, 168, C_INK, 1, 1);
    text("Frames", MARGIN + 10, 188, C_MUTED, 1, 1);
    for (uint8_t zoom = 0; zoom < 3; zoom++) {
        const int x = 150 + zoom * 52;
        unsigned total = 0;
        text(zooms[zoom], x, 50, C_GOLD, 1, 1);
        for (uint8_t i = 0; i < TIME_PARTS; i++) {
            unsigned part = timing_part(zoom, i);
            total += part;
            boot_sprintf(value, "%u.%u", part / 10u, part % 10u);
            text(value, x, 68 + i * 16, C_INK, 1, 1);
        }
        boot_sprintf(value, "%u.%u", total / 10u, total % 10u);
        text(value, x, 168, C_GREEN, 1, 1);
        boot_sprintf(value, "%u", timing_frames(zoom));
        text(value, x, 188, C_MUTED, 1, 1);
    }
    draw_footer("Play at each zoom first   Clear: Back");
}

void render_begin(void)
{
    gfx_Begin();
    draw_set_palette();
    render_field_begin();
    gfx_SetDrawBuffer();
}

void render_end(void)
{
    gfx_End();
}

void render_app(const app_t *app)
{
    if (app->screen != SCREEN_GAME)
        render_field_reset();
    switch (app->screen) {
    case SCREEN_HOME:     draw_home(app); break;
    case SCREEN_ROBOTS:   draw_robots(app); break;
    case SCREEN_GAME:     render_field(&app->view, &app->sim, app->fps); break;
    case SCREEN_SETTINGS: draw_settings(app); break;
    case SCREEN_ABOUT:    draw_about(); break;
    case SCREEN_TIMING:   draw_timing(); break;
    case SCREEN_QUIT:     return;
    }
    gfx_SwapDraw();
}
