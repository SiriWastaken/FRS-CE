#include "render_field.h"

#include <graphx.h>
#include <stdlib.h>
#include <string.h>
#include <ti/sprintf.h>

#include "draw.h"
#include "field.h"
#include "timing.h"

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

/* At 1x the camera never moves, so only what changed is repainted. The background is remembered as a list of
   rectangles, back to front, and painted again wherever something was drawn on top of it. */
#define MAX_SCENE 48 /* 38 used */

static struct scene { int16_t x0, y0, x1, y1; uint8_t color; } scene[MAX_SCENE];
static uint8_t scene_count;
static bool recording;

static void remember(uint8_t color, int x, int y, int w, int h)
{
    if (recording && scene_count < MAX_SCENE)
        scene[scene_count++] = (struct scene){ x, y, x + w, y + h, color };
}

/* Repaints one rectangle of the background, in pixels. */
static void restore(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    if (x0 < 0)
        x0 = 0;
    if (y0 < VIEW_TOP)
        y0 = VIEW_TOP;
    if (x1 > VIEW_WIDTH)
        x1 = VIEW_WIDTH;
    if (y1 > VIEW_BOTTOM)
        y1 = VIEW_BOTTOM;
    if (x0 >= x1 || y0 >= y1)
        return;

    const struct scene *part = scene + scene_count, *end = part;
    do { /* anything behind a part that covers it all is hidden. The first part covers the whole view */
        part--;
    } while (part->x0 > x0 || part->y0 > y0 || part->x1 < x1 || part->y1 < y1);
    for (; part < end; part++) {
        int16_t left = part->x0 > x0 ? part->x0 : x0, right = part->x1 < x1 ? part->x1 : x1;
        int16_t top = part->y0 > y0 ? part->y0 : y0, bottom = part->y1 < y1 ? part->y1 : y1;
        if (left < right && top < bottom) {
            gfx_SetColor(part->color);
            gfx_FillRectangle_NoClip(left, top, right - left, bottom - top);
        }
    }
}

/* Thin parts are at least one pixel wide so they do not vanish at 1x. */
static void fill_rect(const view_t *view, uint8_t color, field_rect_t r)
{
    int x = view_screen_x(view, r.x0);
    int y = view_screen_y(view, r.y1);
    int w = view_screen_x(view, r.x1) - x;
    int h = view_screen_y(view, r.y0) - y;
    if (w <= 0)
        w = 1;
    if (h <= 0)
        h = 1;
    remember(color, x, y, w, h);
    fill(color, x, y, w, h);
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

#define INTAKE_REACH FIELD_UNITS(9) /* past the bumper. Teams that publish it reach 8 to 12 in */
#define ARROW_REACH  FIELD_UNITS(15)

/* Alliance-coloured bumpers, green inside (gold with the hopper up), the intake and an arrow at the front,
   the shooter at the rear (a disc for a turret, a bar for a fixed drum), and the team number. */
static void draw_robot(const view_t *view, const robot_t *robot)
{
    const robot_spec_t *spec = robot->spec;
    const int hx = spec->length * FIELD_UNITS(0.5), hy = spec->width * FIELD_UNITS(0.5);
    const int in_x = hx - FIELD_UNITS(3.5), in_y = hy - FIELD_UNITS(3.5); /* inside the bumpers */
    const int intake = hx + INTAKE_REACH;
    const int arrow[3][2] = { { hx, -FIELD_UNITS(8) }, { hx, FIELD_UNITS(8) }, { hx + ARROW_REACH, 0 } };
    const box_t pose = { robot->body.x >> 8, robot->body.y >> 8, 0, 0, trig_cos(robot->body.heading), trig_sin(robot->body.heading) };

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
    render_field_reset();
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

/* What each of the two frame buffers holds, so that a new frame only has to repaint what differs from it. */
typedef struct { uint16_t x; uint8_t y; } spot_t;
typedef struct {
    bool field;           /* the 1x field is in this buffer, drawn with the key below */
    uint8_t key;          /* everything else that changes the background */
    int16_t robot[4];     /* x0, y0, x1, y1 */
    uint16_t resting;
    spot_t spots[FUEL_TOTAL];
    uint8_t moving;
    int16_t moved[FUEL_MAX_MOVING][2];
    uint16_t score[4], status[6]; /* the figures in the two bars */
} frame_t;

static frame_t frames[2];
static uint8_t back; /* the one being drawn */

void render_field_reset(void)
{
    for (uint8_t i = 0; i < 2; i++) {
        frames[i].field = false;
        frames[i].score[0] = frames[i].status[0] = 0xFFFF; /* no real figure */
    }
}

/* Converting a position to pixels costs far more than drawing the fuel, so the pixels are remembered until
   that fuel moves or the zoom changes. */
static struct cached { fuel_ground_t at; int16_t px, py; } cache[FUEL_TOTAL];

static const struct cached *fuel_pixels(const view_t *view, const fuel_t *fuel, uint16_t i)
{
    static uint8_t cache_zoom = 0xFF;
    const fuel_ground_t *ball = &fuel->ground[i];
    struct cached *c = &cache[i];
    if (cache_zoom != view->zoom) {
        cache_zoom = view->zoom;
        for (uint16_t j = 0; j < FUEL_TOTAL; j++)
            cache[j].at.x = -1;
    }
    if (c->at.x != ball->x || c->at.y != ball->y) {
        c->at = *ball;
        c->px = view_pixels(view, ball->x);
        c->py = view_pixels(view, ball->y);
    }
    return c;
}

/* At 1x: works out where the resting fuel goes, and clears any that has moved if the last frame is being kept. */
static void place_resting_fuel(const view_t *view, const fuel_t *fuel, bool changes_only)
{
    const int16_t left = view_pixels(view, view->x) - VIEW_WIDTH / 2 + 1, top = view_pixels(view, view->y) + VIEW_TOP + VIEW_HEIGHT / 2 - 1;
    frame_t *frame = &frames[back];
    const uint16_t count = fuel->ground_count, old = changes_only ? frame->resting : 0;

    for (uint16_t i = 0; i < count || i < old; i++) {
        spot_t *spot = &frame->spots[i], now = *spot;
        if (i < count) {
            const struct cached *c = fuel_pixels(view, fuel, i);
            now = (spot_t){ c->px - left, top - c->py };
            if (spot->x == now.x && spot->y == now.y)
                continue;
        }
        if (i < old)
            restore(spot->x, spot->y, spot->x + 3, spot->y + 3);
        *spot = now;
    }
    frame->resting = count;
}

/* Up to 504 every frame. */
static void draw_resting_fuel(const view_t *view, const fuel_t *fuel)
{
    const uint8_t zoom = view->zoom;

    if (!zoom) { /* nothing needs clipping, and 3x3 pixels are a full square */
        const spot_t *spot = frames[back].spots, *end = spot + fuel->ground_count;
        for (; spot < end; spot++) {
            uint8_t *pixel = &gfx_vbuffer[spot->y][spot->x];
            pixel[0] = pixel[1] = pixel[2] = C_FUEL;
            pixel += GFX_LCD_WIDTH;
            pixel[0] = pixel[1] = pixel[2] = C_FUEL;
            pixel += GFX_LCD_WIDTH;
            pixel[0] = pixel[1] = pixel[2] = C_FUEL;
        }
        return;
    }

    /* Only the cells in view, with a margin for fuel that sticks out of its cell. */
    const uint8_t half = fuel_size[zoom] / 2;
    const int16_t left = view_pixels(view, view->x) - VIEW_WIDTH / 2 + half;
    const int16_t top = view_pixels(view, view->y) + VIEW_TOP + VIEW_HEIGHT / 2 - half;
    const int half_x = (int)(VIEW_WIDTH / 2 * 4096L / VIEW_SCALE >> zoom) + FIELD_UNITS(6);
    const int half_y = (int)(VIEW_HEIGHT / 2 * 4096L / VIEW_SCALE >> zoom) + FIELD_UNITS(6);
    const int x0 = view->x - half_x, x1 = view->x + half_x, y0 = view->y - half_y, y1 = view->y + half_y;
    const uint8_t column0 = FUEL_CELL(x0 > 0 ? x0 : 0), column1 = FUEL_CELL(x1 < FIELD_LENGTH ? x1 : FIELD_LENGTH);
    const uint8_t row0 = FUEL_CELL(y0 > 0 ? y0 : 0), row1 = FUEL_CELL(y1 < FIELD_WIDTH ? y1 : FIELD_WIDTH);
    for (uint8_t row = row0; row <= row1; row++)
        for (uint8_t column = column0; column <= column1; column++)
            for (uint16_t i = fuel->cells[row][column]; i != FUEL_NONE; i = fuel->next[i]) {
                const struct cached *c = fuel_pixels(view, fuel, i);
                draw_fuel(zoom, c->px - left, top - c->py);
            }
}

static void draw_moving_fuel(const view_t *view, const fuel_t *fuel, bool flying)
{
    const uint8_t half = fuel_size[view->zoom] / 2;
    for (uint8_t i = 0; i < fuel->moving_count; i++) {
        const fuel_moving_t *ball = &fuel->moving[i];
        if ((ball->flight != 0) == flying) {
            int16_t *moved = frames[back].moved[i];
            moved[0] = view_screen_x(view, ball->x >> 8) - half;
            moved[1] = view_screen_y(view, ball->y >> 8) - half;
            draw_fuel(view->zoom, moved[0], moved[1]);
        }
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

/* Scores and clock. Text is slow, so both bars are only redrawn when one of their figures changes. */
static void draw_scoreboard(const match_t *match)
{
    const uint8_t seconds = match_seconds(match);
    const uint16_t now[4] = { match->score[0], match->score[1], seconds,
                              match_hub_active(match, ALLIANCE_BLUE) | match_hub_active(match, ALLIANCE_RED) << 1 };
    char buffer[8];

    if (!memcmp(frames[back].score, now, sizeof now))
        return;
    memcpy(frames[back].score, now, sizeof now);
    fill(C_BG, 90, 0, VIEW_WIDTH - 180, VIEW_TOP);
    draw_score(match, ALLIANCE_BLUE, 0);
    draw_score(match, ALLIANCE_RED, VIEW_WIDTH - 90);
    boot_sprintf(buffer, "%u:%u%u", seconds / 60u, seconds % 60u / 10u, seconds % 10u); /* no %02u in the OS version */
    text_centered(buffer, VIEW_WIDTH / 2, 3, C_INK, 2, 2);
}

static void draw_status(const view_t *view, const sim_t *sim, uint8_t fps)
{
    static const char *const phases[] = {
        "Ready", "Auto", "Auto", "Transition", "Shift 1", "Shift 2", "Shift 3", "Shift 4", "End game", "Final", "Final",
    };
    static const char *const zooms[] = { "1x", "2x", "4x" };
    const robot_t *robot = &sim->robot;
    const uint8_t capacity = sim_capacity(robot);
    const uint16_t now[6] = { robot->fuel, capacity, sim->match.phase, fps, view->zoom, robot->alliance };
    char buffer[24];

    if (!memcmp(frames[back].status, now, sizeof now))
        return;
    memcpy(frames[back].status, now, sizeof now);
    fill(C_BG, 0, VIEW_BOTTOM, VIEW_WIDTH, GFX_LCD_HEIGHT - VIEW_BOTTOM);
    draw_footer(robot->alliance == ALLIANCE_RED ? "Red" : "Blue");
    boot_sprintf(buffer, "Fuel %u/%u", (unsigned)robot->fuel, (unsigned)capacity);
    text(buffer, 60, 228, robot->fuel == capacity ? C_GOLD : C_INK, 1, 1);
    text(phases[sim->match.phase], 156, 228, C_INK, 1, 1);
    boot_sprintf(buffer, "%u fps", (unsigned)fps);
    text(buffer, 238, 228, C_MUTED, 1, 1);
    text(zooms[view->zoom], 296, 228, C_MUTED, 1, 1);
}

/* Hopper state in the bottom left of the field, with the reason when the key would do nothing. */
static void draw_hopper(const sim_t *sim, hopper_t state)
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

/* The empty field, painting almost nothing twice: filling is most of the work of a frame. */
static void draw_background(const view_t *view, const match_t *match)
{
    const int16_t mid = FIELD_LENGTH / 2, half_line = FIELD_UNITS(1), rail = FIELD_UNITS(3), zone = FIELD_UNITS(156.6);
    const int left = view_screen_x(view, 0), right = view_screen_x(view, FIELD_LENGTH);
    const int top = view_screen_y(view, FIELD_WIDTH + rail), bottom = view_screen_y(view, -rail);

    scene_count = 0;
    recording = view->zoom == 0;
    remember(C_BG, 0, VIEW_TOP, VIEW_WIDTH, VIEW_HEIGHT);
    if (top > VIEW_TOP)
        fill(C_BG, 0, VIEW_TOP, VIEW_WIDTH, top - VIEW_TOP);
    if (bottom < VIEW_BOTTOM)
        fill(C_BG, 0, bottom, VIEW_WIDTH, VIEW_BOTTOM - bottom);
    if (left > 0)
        fill(C_BG, 0, VIEW_TOP, left, VIEW_HEIGHT);
    if (right < VIEW_WIDTH)
        fill(C_BG, right, VIEW_TOP, VIEW_WIDTH - right, VIEW_HEIGHT);
    fill_rect(view, C_MUTED, (field_rect_t){ 0, FIELD_WIDTH, FIELD_LENGTH, FIELD_WIDTH + rail }); /* guardrails */
    fill_rect(view, C_MUTED, (field_rect_t){ 0, -rail, FIELD_LENGTH, 0 });
    fill_rect(view, C_CARPET, (field_rect_t){ zone, 0, FIELD_LENGTH - zone, FIELD_WIDTH });
    fill_rect(view, C_INK, (field_rect_t){ mid - half_line, 0, mid + half_line, FIELD_WIDTH });
    draw_elements(view, FIELD_ZONE, FIELD_UPRIGHT, match);
    recording = false;
}

/* The hub openings are not rectangles, so the background list does not have them. */
static void draw_hub_openings(const view_t *view)
{
    for (uint8_t i = 0; i < FIELD_ELEMENT_COUNT; i++)
        if (field_elements[i].kind == FIELD_HUB)
            for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++)
                draw_hub_opening(view, field_rect(&field_elements[i], a));
}

/* Notes the pixels the robot covers, whichever way it points. */
static void note_robot(const view_t *view, const robot_t *robot, int16_t area[4])
{
    const int front = robot->spec->length * FIELD_UNITS(0.5) + ARROW_REACH, side = robot->spec->width * FIELD_UNITS(0.5);
    const int c = abs(trig_cos(robot->body.heading)), s = abs(trig_sin(robot->body.heading));
    const int x = view_screen_x(view, robot->body.x >> 8), y = view_screen_y(view, robot->body.y >> 8);
    int reach_x = view_pixels(view, (front * c + side * s) >> 8) + 3, reach_y = view_pixels(view, (front * s + side * c) >> 8) + 3;
    if (reach_x < 11) /* the team number can stick out */
        reach_x = 11;
    area[0] = x - reach_x;
    area[1] = y - reach_y;
    area[2] = x + reach_x + 1;
    area[3] = y + reach_y + 1;
}

void render_field(const view_t *view, const sim_t *sim, uint8_t fps)
{
    const match_t *match = &sim->match;
    const fuel_t *fuel = &sim->fuel;
    const hopper_t hopper = sim_hopper(sim);
    const uint8_t key = match_hub_active(match, ALLIANCE_BLUE) | match_hub_active(match, ALLIANCE_RED) << 1 |
                        hopper << 2 | sim->robot.raised << 4;
    const bool keep = view->zoom == 0 && match->phase != MATCH_READY && match->phase != MATCH_DONE; /* no panel */
    frame_t *frame = &frames[back];
    const bool changes_only = keep && frame->field && frame->key == key;

    gfx_Wait(); /* fuel is written straight to the buffer, which may still be on the screen */
    timing_mark(TIME_WAIT);
    gfx_SetClipRegion(0, VIEW_TOP, VIEW_WIDTH, VIEW_BOTTOM);
    if (changes_only) {
        restore(frame->robot[0], frame->robot[1], frame->robot[2], frame->robot[3]);
        for (uint8_t i = 0; i < frame->moving; i++) {
            const int16_t x = frame->moved[i][0], y = frame->moved[i][1];
            restore(x, y, x + 3, y + 3);
        }
    } else {
        draw_background(view, match);
    }
    timing_mark(TIME_FIELD);
    if (view->zoom == 0)
        place_resting_fuel(view, fuel, changes_only);
    timing_mark(TIME_FUEL);
    if (changes_only)
        draw_hub_openings(view);
    frame->field = keep;
    frame->key = key;
    note_robot(view, &sim->robot, frame->robot);
    frame->moving = fuel->moving_count;

    timing_mark(TIME_FIELD);
    draw_resting_fuel(view, fuel);
    draw_moving_fuel(view, fuel, false);
    timing_mark(TIME_FUEL);
    draw_robot(view, &sim->robot);
    draw_elements(view, FIELD_RUNG, FIELD_TRENCH_ARM, match); /* overhead */
    timing_mark(TIME_ROBOT);
    draw_moving_fuel(view, fuel, true);
    timing_mark(TIME_FUEL);
    gfx_SetClipRegion(0, 0, GFX_LCD_WIDTH, GFX_LCD_HEIGHT);

    draw_hopper(sim, hopper);
    draw_scoreboard(match);
    draw_status(view, sim, fps);
    if (match->phase == MATCH_READY)
        draw_start_panel(sim->robot.spec);
    else if (match->phase == MATCH_DONE)
        draw_result_panel(sim);
    timing_mark(TIME_BARS);
    back ^= 1;
}
