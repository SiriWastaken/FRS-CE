#include "render_parts.h"

#include <graphx.h>
#include <ti/sprintf.h>

#include "draw.h"

/* Score on the alliance colour. The gold bar means the hub is active. */
static void draw_score(uint16_t score, bool lit, alliance_t alliance)
{
    const int x = alliance == ALLIANCE_RED ? VIEW_WIDTH - 90 : 0;
    char buffer[8];
    fill(alliance == ALLIANCE_RED ? C_RED : C_BLUE, x, 0, 90, VIEW_TOP);
    if (lit)
        fill(C_GOLD, x, VIEW_TOP - 3, 90, 3);
    boot_sprintf(buffer, "%u", (unsigned)score);
    text_centered(buffer, x + 45, 2, C_INK, 2, 2);
}

/* Clears one figure in the bottom bar and writes it again. */
static void status(const char *s, int x, int width, uint8_t color)
{
    fill(C_BG, x, 227, width, 10);
    text(s, x, 228, color, 1, 1);
}

void bars_draw(bars_t *shown, const view_t *view, const sim_t *sim, uint8_t fps)
{
    static const char *const phases[] = {
        "Ready", "Auto", "Auto", "Transition", "Shift 1", "Shift 2", "Shift 3", "Shift 4", "End game", "Final", "Final",
    };
    static const char *const zooms[] = { "1x", "2x", "4x" };
    const match_t *match = &sim->match;
    const robot_t *robot = &sim->robot;
    const uint8_t seconds = match_seconds(match), capacity = sim_capacity(robot);
    const bool all = !shown->drawn || shown->alliance != robot->alliance;
    char buffer[24];

    if (all) {
        fill(C_BG, 90, 0, VIEW_WIDTH - 180, VIEW_TOP);
        fill(C_BG, 0, VIEW_BOTTOM, VIEW_WIDTH, GFX_LCD_HEIGHT - VIEW_BOTTOM);
        draw_footer(robot->alliance == ALLIANCE_RED ? "Red" : "Blue");
    }
    for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++) {
        const bool lit = match_hub_active(match, a);
        const uint16_t score = match->score[a] | (lit ? 0x8000 : 0);
        if (all || shown->score[a] != score) {
            shown->score[a] = score;
            draw_score(match->score[a], lit, a);
        }
    }
    if (all || shown->seconds != seconds) {
        fill(C_BG, 110, 3, 100, 16);
        boot_sprintf(buffer, "%u:%u%u", seconds / 60u, seconds % 60u / 10u, seconds % 10u); /* no %02u in the OS version */
        text_centered(buffer, VIEW_WIDTH / 2, 3, C_INK, 2, 2);
    }
    if (all || shown->fuel != robot->fuel || shown->capacity != capacity) {
        boot_sprintf(buffer, "Fuel %u/%u", (unsigned)robot->fuel, (unsigned)capacity);
        status(buffer, 60, 94, robot->fuel == capacity ? C_GOLD : C_INK);
    }
    if (all || shown->phase != match->phase)
        status(phases[match->phase], 156, 80, C_INK);
    if (all || shown->fps != fps) {
        boot_sprintf(buffer, "%u fps", (unsigned)fps);
        status(buffer, 238, 56, C_MUTED);
    }
    if (all || shown->zoom != view->zoom)
        status(zooms[view->zoom], 296, 20, C_MUTED);

    shown->drawn = true;
    shown->alliance = robot->alliance;
    shown->seconds = seconds;
    shown->phase = match->phase;
    shown->fps = fps;
    shown->zoom = view->zoom;
    shown->fuel = robot->fuel;
    shown->capacity = capacity;
}

/* With the reason when the key would do nothing. */
void hopper_draw(const sim_t *sim, hopper_t state)
{
    const char *label = state == HOPPER_TOO_FULL ? "Hopper up: too full to lower"
                      : state == HOPPER_UNDER_TRENCH ? "Hopper down: under trench"
                      : sim->robot.raised ? "Hopper up" : "Hopper down";
    if (state == HOPPER_NONE)
        return;
    gfx_SetTextScale(1, 1);
    fill(C_SURFACE, 0, VIEW_BOTTOM - 13, gfx_GetStringWidth(label) + 20, 13);
    text(label, 14, VIEW_BOTTOM - 10, sim->robot.raised ? C_GOLD : C_INK, 1, 1);
}

void panel_draw_start(const robot_spec_t *spec)
{
    static const char *const lines[][2] = {
        { "Arrows", "Drive" },
        { "2nd / Mode", "Turn left / right" },
        { "Alpha (hold)", "Shoot, or pass" },
        { "X,T,0,n", "Hopper up / down" },
        { "Zoom", "Change the view" },
        { "Clear", "Quit" },
    };
    panel(30, 44, 260, 156);
    int y = 58;
    for (uint8_t i = 0; i < sizeof lines / sizeof *lines; i++) {
        if (i == 3 && !spec->hopper)
            continue;
        text(lines[i][0], 44, y, C_GOLD, 1, 1);
        text(lines[i][1], 150, y, C_INK, 1, 1);
        y += 19;
    }
    text_centered("Enter: Start the match", VIEW_WIDTH / 2, 178, C_GREEN, 1, 1);
}

void panel_draw_result(const sim_t *sim)
{
    char buffer[8];
    panel(50, 72, 220, 100);
    text_centered("FINAL SCORE", VIEW_WIDTH / 2, 84, C_INK, 2, 2);
    boot_sprintf(buffer, "%u", (unsigned)sim->match.score[sim->robot.alliance]);
    text_centered(buffer, VIEW_WIDTH / 2, 110, C_GOLD, 3, 3);
    text_centered("Enter: Play again   Clear: Quit", VIEW_WIDTH / 2, 148, C_MUTED, 1, 1);
}
