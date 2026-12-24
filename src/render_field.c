#include "render_field.h"

#include <graphx.h>
#include <string.h>
#include <ti/sprintf.h>

#include "draw.h"
#include "field.h"

/* Colour of each element kind, blue then red. */
static const uint8_t colors[][2] = {
    [FIELD_ZONE]        = { C_ZONE_BLUE, C_ZONE_RED },
    [FIELD_START_LINE]  = { C_BLUE, C_RED },
    [FIELD_WALL]        = { C_BLUE, C_RED },
    [FIELD_OUTPOST]     = { C_GOLD, C_GOLD },
    [FIELD_TOWER_BASE]  = { C_DISC, C_DISC },
    [FIELD_DEPOT]       = { C_BLUE, C_RED },
    [FIELD_BUMP]        = { C_BUMP_BLUE, C_BUMP_RED },
    [FIELD_TRENCH_BASE] = { C_BLUE, C_RED },
    [FIELD_HUB]         = { C_BLUE, C_RED },
    [FIELD_UPRIGHT]     = { C_METAL, C_METAL },
    [FIELD_RUNG]        = { C_BLUE, C_RED },
    [FIELD_TRENCH_ARM]  = { C_METAL, C_METAL },
};

/* Thin parts are at least one pixel wide so they do not vanish at 1x. */
static void fill_rect(const view_t *view, uint8_t color, field_rect_t r)
{
    int x = view_screen_x(view, r.x0);
    int y = view_screen_y(view, r.y1);
    int w = view_screen_x(view, r.x1) - x;
    int h = view_screen_y(view, r.y0) - y;
    fill(color, x, y, w > 0 ? w : 1, h > 0 ? h : 1);
}

/* Hexagonal opening, 41.7 in across its flats, with corners pointing along the field. */
static void draw_hub_opening(const view_t *view, field_rect_t hub)
{
    int cx = (hub.x0 + hub.x1) / 2, cy = (hub.y0 + hub.y1) / 2;
    int corner = FIELD_UNITS(24.07);
    int left = view_screen_x(view, cx - corner), right = view_screen_x(view, cx + corner);
    int x0 = view_screen_x(view, cx - corner / 2), x1 = view_screen_x(view, cx + corner / 2);
    int top = view_screen_y(view, cy + FIELD_UNITS(20.85)), bottom = view_screen_y(view, cy - FIELD_UNITS(20.85));
    int mid = (top + bottom) / 2;

    fill(C_DISC, x0, top, x1 - x0 + 1, bottom - top + 1);
    gfx_FillTriangle(left, mid, x0, top, x0, bottom);
    gfx_FillTriangle(right, mid, x1, top, x1, bottom);
}

static void draw_element(const view_t *view, const field_element_t *element, alliance_t alliance, const match_t *match)
{
    field_rect_t r = field_rect(element, alliance);
    bool dark = element->kind == FIELD_HUB && !match_hub_active(match, alliance); /* its lights are off */
    fill_rect(view, dark ? C_MUTED : colors[element->kind][alliance], r);

    if (element->kind == FIELD_HUB) {
        draw_hub_opening(view, r);
    } else if (element->kind == FIELD_BUMP) {
        int16_t ridge = (r.x0 + r.x1) / 2;
        r.x0 = ridge - FIELD_UNITS(0.5);
        r.x1 = ridge + FIELD_UNITS(0.5);
        fill_rect(view, alliance == ALLIANCE_RED ? C_RED : C_BLUE, r);
    }
}

/* Draws the elements whose kind is in [first, last]. */
static void draw_elements(const view_t *view, field_kind_t first, field_kind_t last, const match_t *match)
{
    for (uint8_t i = 0; i < FIELD_ELEMENT_COUNT; i++) {
        const field_element_t *element = &field_elements[i];
        if (element->kind >= first && element->kind <= last) {
            draw_element(view, element, ALLIANCE_BLUE, match);
            draw_element(view, element, ALLIANCE_RED, match);
        }
    }
}

/* Converts points in the robot's own frame, where +x is its front, to pixels. */
static void robot_points(const view_t *view, const box_t *pose, const int points[][2], int pixels[][2], uint8_t count)
{
    for (uint8_t i = 0; i < count; i++) {
        int x = points[i][0], y = points[i][1];
        pixels[i][0] = view_screen_x(view, pose->x + ((x * pose->c - y * pose->s) >> 8));
        pixels[i][1] = view_screen_y(view, pose->y + ((x * pose->s + y * pose->c) >> 8));
    }
}

#define MAX_CORNERS 8

/* Fills a convex shape given in the robot's own frame. */
static void fill_shape(const view_t *view, const box_t *pose, uint8_t color, const int corners[][2], uint8_t count)
{
    int p[MAX_CORNERS][2];
    robot_points(view, pose, corners, p, count);
    gfx_SetColor(color);
    for (uint8_t i = 2; i < count; i++)
        gfx_FillTriangle(p[0][0], p[0][1], p[i - 1][0], p[i - 1][1], p[i][0], p[i][1]);
}

static void fill_bar(const view_t *view, const box_t *pose, uint8_t color, int x0, int x1, int half_width)
{
    const int corners[4][2] = { { x0, -half_width }, { x1, -half_width }, { x1, half_width }, { x0, half_width } };
    fill_shape(view, pose, color, corners, 4);
}

/* Fills the robot's outline. ponytail: looks only. Collisions still use the full rectangle. */
static void fill_body(const view_t *view, const box_t *pose, uint8_t color, uint8_t shape, int hx, int hy)
{
    if (shape == SHAPE_CHAMFERED) {
        const int cut = FIELD_UNITS(6);
        const int corners[6][2] = {
            { hx, -hy }, { hx, hy }, { cut - hx, hy }, { -hx, hy - cut }, { -hx, cut - hy }, { cut - hx, -hy },
        };
        fill_shape(view, pose, color, corners, 6);
    } else if (shape == SHAPE_TRAPEZOID) {
        const int rear = hy * 3 / 4;
        const int corners[4][2] = { { hx, -hy }, { hx, hy }, { -hx, rear }, { -hx, -rear } };
        fill_shape(view, pose, color, corners, 4);
    } else if (shape == SHAPE_ROUND) {
        const int x = hy - hx, a = hy * 3 / 8, b = hy * 7 / 10, c = hy * 15 / 16, front = hy * 17 / 20;
        const int corners[8][2] = {
            { hx, -front }, { hx, front }, { x, hy }, { x - b, b }, { x - c, a },
            { x - c, -a }, { x - b, -b }, { x, -hy },
        };
        fill_shape(view, pose, color, corners, 8);
    } else {
        fill_bar(view, pose, color, -hx, hx, hy);
    }
}

/* Team number in 3x5 digits, small enough to fit on a robot even at 1x. */
static void draw_team(const char *team, uint8_t zoom, int cx, int cy)
{
    static const uint16_t digits[10] = { /* rows from the top, 3 bits each */
        075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717,
    };
    const uint8_t size = zoom ? 2 : 1;
    const int width = ((int)strlen(team) * 4 - 1) * size;
    int x = cx - width / 2;
    const int y = cy - 5 * size / 2;

    fill(C_BG, x - 1, y - 1, width + 2, 5 * size + 2); /* keeps it readable where it is wider than the robot */
    gfx_SetColor(C_INK);
    for (; *team; team++, x += 4 * size) {
        uint16_t bits = digits[*team - '0'];
        for (int8_t row = 4; row >= 0; row--)
            for (int8_t column = 2; column >= 0; column--, bits >>= 1)
                if (bits & 1)
                    gfx_FillRectangle(x + column * size, y + row * size, size, size);
    }
}

/* Alliance-coloured bumpers, green inside (gold with the hopper up), the intake and an arrow at the front,
   the shooter at the rear (a disc for a turret, a bar for a fixed drum), and the team number. */
static void draw_robot(const view_t *view, const robot_t *robot)
{
    const robot_spec_t *spec = robot->spec;
    const int hx = spec->length * FIELD_UNITS(0.5), hy = spec->width * FIELD_UNITS(0.5);
    const int in_x = hx - FIELD_UNITS(3.5), in_y = hy - FIELD_UNITS(3.5); /* inside the bumpers */
    const int intake = hx + FIELD_UNITS(9); /* teams that publish it reach 8 to 12 in past the bumper */
    const int arrow[3][2] = { { hx, -FIELD_UNITS(8) }, { hx, FIELD_UNITS(8) }, { intake + FIELD_UNITS(6), 0 } };
    const box_t pose = { robot->x >> 8, robot->y >> 8, 0, 0, trig_cos(robot->heading), trig_sin(robot->heading) };

    fill_bar(view, &pose, C_METAL, hx, intake, in_y);
    fill_bar(view, &pose, C_LINE, hx, intake - FIELD_UNITS(3), in_y - FIELD_UNITS(2));
    fill_body(view, &pose, robot->alliance == ALLIANCE_RED ? C_RED : C_BLUE, spec->shape, hx, hy);
    fill_body(view, &pose, robot->raised ? C_GOLD : C_GREEN, spec->shape, in_x, in_y);
    if (spec->turrets) {
        const int x = spec->turret_x * FIELD_UNITS(1), y = spec->turret_y * FIELD_UNITS(1);
        const int centres[2][2] = { { x, y }, { x, -y } };
        int p[2][2];
        robot_points(view, &pose, centres, p, spec->turrets);
        gfx_SetColor(C_DISC);
        for (uint8_t i = 0; i < spec->turrets; i++)
            gfx_FillCircle(p[i][0], p[i][1], 3 << view->zoom);
    } else {
        fill_bar(view, &pose, C_DISC, FIELD_UNITS(1) - in_x, FIELD_UNITS(5) - in_x, in_y - FIELD_UNITS(2));
    }
    fill_shape(view, &pose, C_INK, arrow, 3);
    draw_team(spec->team, view->zoom, view_screen_x(view, pose.x), view_screen_y(view, pose.y));
}

/* One round sprite per zoom level. Fuel is 5.91 in across: 2.8, 5.7 and 11.3 pixels. */
static const uint8_t fuel_size[] = { 3, 6, 11 };
static uint8_t fuel_sprites[3][2 + 11 * 11];

void render_field_begin(void)
{
    gfx_SetTransparentColor(C_BG);
    for (uint8_t i = 0; i < 3; i++) {
        uint8_t size = fuel_size[i], *pixel = fuel_sprites[i];
        *pixel++ = size;
        *pixel++ = size;
        for (int y = 1 - size; y < size; y += 2)
            for (int x = 1 - size; x < size; x += 2)
                *pixel++ = x * x + y * y <= size * size ? C_FUEL : C_BG;
    }
}

static void draw_fuel(uint8_t zoom, int sx, int sy)
{
    const uint8_t size = fuel_size[zoom];
    const gfx_sprite_t *sprite = (const gfx_sprite_t *)fuel_sprites[zoom];

    if (sx <= -size || sx >= VIEW_WIDTH || sy <= VIEW_TOP - size || sy >= VIEW_BOTTOM)
        return;
    if (sx >= 0 && sx <= VIEW_WIDTH - size && sy >= VIEW_TOP && sy <= VIEW_BOTTOM - size)
        gfx_TransparentSprite_NoClip(sprite, sx, sy); /* faster, and nearly always possible */
    else
        gfx_TransparentSprite(sprite, sx, sy);
}

/* Resting fuel, up to 504 every frame. Converting a position to pixels costs far more than drawing the
   fuel, so the pixels are remembered until that fuel moves or the zoom changes. */
static void draw_resting_fuel(const view_t *view, const fuel_t *fuel)
{
    static struct cached { fuel_ground_t at; int16_t px, py; } cache[FUEL_TOTAL];
    static uint8_t cache_zoom = 0xFF;
    const uint8_t zoom = view->zoom, half = fuel_size[zoom] / 2;
    const int16_t left = view_pixels(view, view->x) - VIEW_WIDTH / 2 + half;
    const int16_t top = view_pixels(view, view->y) + VIEW_TOP + VIEW_HEIGHT / 2 - half;

    if (cache_zoom != zoom) {
        cache_zoom = zoom;
        for (struct cached *c = cache; c < cache + FUEL_TOTAL; c++)
            c->at.x = -1;
    }

    const fuel_ground_t *ball = fuel->ground, *end = ball + fuel->ground_count;
    for (struct cached *c = cache; ball < end; ball++, c++) {
        if (c->at.x != ball->x || c->at.y != ball->y) {
            c->at = *ball;
            c->px = view_pixels(view, ball->x);
            c->py = view_pixels(view, ball->y);
        }
        int16_t sx = c->px - left, sy = top - c->py;
        if (zoom) {
            draw_fuel(zoom, sx, sy);
        } else { /* the whole field is visible, so nothing needs clipping, and 3x3 pixels are a full square */
            uint8_t *pixel = &gfx_vbuffer[sy][sx];
            pixel[0] = pixel[1] = pixel[2] = C_FUEL;
            pixel += GFX_LCD_WIDTH;
            pixel[0] = pixel[1] = pixel[2] = C_FUEL;
            pixel += GFX_LCD_WIDTH;
            pixel[0] = pixel[1] = pixel[2] = C_FUEL;
        }
    }
}

static void draw_moving_fuel(const view_t *view, const fuel_t *fuel, bool flying)
{
    const uint8_t half = fuel_size[view->zoom] / 2;
    for (uint8_t i = 0; i < fuel->moving_count; i++) {
        const fuel_moving_t *ball = &fuel->moving[i];
        if ((ball->flight != 0) == flying)
            draw_fuel(view->zoom, view_screen_x(view, ball->x >> 8) - half, view_screen_y(view, ball->y >> 8) - half);
    }
}

/* Score on the alliance colour. The gold bar means the hub is active. */
static void draw_score(const match_t *match, alliance_t alliance, int x)
{
    char buffer[8];
    fill(alliance == ALLIANCE_RED ? C_RED : C_BLUE, x, 0, 90, VIEW_TOP);
    if (match_hub_active(match, alliance))
        fill(C_GOLD, x, VIEW_TOP - 3, 90, 3);
    boot_sprintf(buffer, "%u", (unsigned)match->score[alliance]);
    text_centered(buffer, x + 45, 2, C_INK, 2, 2);
}

static void draw_scoreboard(const view_t *view, const sim_t *sim, uint8_t fps)
{
    static const char *const phases[] = {
        "Ready", "Auto", "Auto", "Transition", "Shift 1", "Shift 2", "Shift 3", "Shift 4", "End game", "Final", "Final",
    };
    static const char *const zooms[] = { "1x", "2x", "4x" };
    const robot_t *robot = &sim->robot;
    uint8_t seconds = match_seconds(&sim->match);
    char buffer[24];

    draw_score(&sim->match, ALLIANCE_BLUE, 0);
    draw_score(&sim->match, ALLIANCE_RED, VIEW_WIDTH - 90);
    boot_sprintf(buffer, "%u:%u%u", seconds / 60u, seconds % 60u / 10u, seconds % 10u); /* no %02u in the OS version */
    text_centered(buffer, VIEW_WIDTH / 2, 3, C_INK, 2, 2);

    draw_footer(robot->alliance == ALLIANCE_RED ? "Red" : "Blue");
    boot_sprintf(buffer, "Fuel %u/%u", (unsigned)robot->fuel, (unsigned)sim_capacity(robot));
    text(buffer, 60, 228, robot->fuel == sim_capacity(robot) ? C_GOLD : C_INK, 1, 1);
    text(phases[sim->match.phase], 156, 228, C_INK, 1, 1);
    boot_sprintf(buffer, "%u fps", (unsigned)fps);
    text(buffer, 238, 228, C_MUTED, 1, 1);
    text(zooms[view->zoom], 296, 228, C_MUTED, 1, 1);
}

/* Hopper state in the bottom left of the field, with the reason when the key would do nothing. */
static void draw_hopper(const sim_t *sim)
{
    hopper_t state = sim_hopper(sim);
    const char *label = state == HOPPER_TOO_FULL ? "Hopper up: too full to lower"
                      : state == HOPPER_UNDER_TRENCH ? "Hopper down: under trench"
                      : sim->robot.raised ? "Hopper up" : "Hopper down";
    if (state == HOPPER_NONE)
        return;
    gfx_SetTextScale(1, 1);
    fill(C_SURFACE, 0, VIEW_BOTTOM - 13, gfx_GetStringWidth(label) + 20, 13);
    text(label, 14, VIEW_BOTTOM - 10, sim->robot.raised ? C_GOLD : C_INK, 1, 1);
}

static void draw_start_panel(const robot_spec_t *spec)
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

static void draw_result_panel(const sim_t *sim)
{
    char buffer[8];
    panel(50, 72, 220, 100);
    text_centered("FINAL SCORE", VIEW_WIDTH / 2, 84, C_INK, 2, 2);
    boot_sprintf(buffer, "%u", (unsigned)sim->match.score[sim->robot.alliance]);
    text_centered(buffer, VIEW_WIDTH / 2, 110, C_GOLD, 3, 3);
    text_centered("Enter: Play again   Clear: Quit", VIEW_WIDTH / 2, 148, C_MUTED, 1, 1);
}

void render_field(const view_t *view, const sim_t *sim, uint8_t fps)
{
    const int16_t mid = FIELD_LENGTH / 2, half_line = FIELD_UNITS(1), rail = FIELD_UNITS(3);
    const match_t *match = &sim->match;
    const fuel_t *fuel = &sim->fuel;

    gfx_FillScreen(C_BG);
    gfx_SetClipRegion(0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM);
    fill_rect(view, C_MUTED, (field_rect_t){ 0, -rail, FIELD_LENGTH, FIELD_WIDTH + rail }); /* guardrails */
    fill_rect(view, C_CARPET, (field_rect_t){ 0, 0, FIELD_LENGTH, FIELD_WIDTH });
    fill_rect(view, C_INK, (field_rect_t){ mid - half_line, 0, mid + half_line, FIELD_WIDTH });
    draw_elements(view, FIELD_ZONE, FIELD_UPRIGHT, match);
    draw_resting_fuel(view, fuel);
    draw_moving_fuel(view, fuel, false);
    draw_robot(view, &sim->robot);
    draw_elements(view, FIELD_RUNG, FIELD_TRENCH_ARM, match); /* overhead */
    draw_moving_fuel(view, fuel, true);
    gfx_SetClipRegion(0, 0, GFX_LCD_WIDTH, GFX_LCD_HEIGHT);

    draw_hopper(sim);
    draw_scoreboard(view, sim, fps);
    if (match->phase == MATCH_READY)
        draw_start_panel(sim->robot.spec);
    else if (match->phase == MATCH_DONE)
        draw_result_panel(sim);
}
