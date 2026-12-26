#include "render_parts.h"

#include <graphx.h>
#include <stdlib.h>
#include <string.h>

#include "draw.h"

/* Sizes of the drawn parts, in inches of an FRC robot. Those on a small field are about 18 in and have no bumpers. */
#define PART(inches) (FIELD_IS_SMALL ? FIELD_UNITS((inches) * 0.4) : FIELD_UNITS(inches))

/* The robot's own frame: +x is its front. (x, y) is where its centre is on the screen. Everything is rounded from
   there, so that it looks the same wherever it stands and a saved picture can be used again. */
typedef struct {
    const view_t *view;
    int x, y, c, s;
} pose_t;

static angle_t drawn_angle(const robot_t *robot)
{
    return (robot->body.heading + 256) & 0xFE00; /* the nearest of 128 directions */
}

/* Converts points in the robot's own frame to pixels. */
static void robot_points(const pose_t *pose, const int points[][2], int pixels[][2], uint8_t count)
{
    for (uint8_t i = 0; i < count; i++) {
        int x = points[i][0], y = points[i][1];
        pixels[i][0] = pose->x + view_length(pose->view, (x * pose->c - y * pose->s) >> 8);
        pixels[i][1] = pose->y - view_length(pose->view, (x * pose->s + y * pose->c) >> 8);
    }
}

#define MAX_CORNERS 8

/* Fills a convex shape given in the robot's own frame. */
static void fill_shape(const pose_t *pose, uint8_t color, const int corners[][2], uint8_t count)
{
    int p[MAX_CORNERS][2];
    robot_points(pose, corners, p, count);
    fill_convex(color, p, count);
}

static void fill_bar(const pose_t *pose, uint8_t color, int x0, int x1, int half_width)
{
    const int corners[4][2] = { { x0, -half_width }, { x1, -half_width }, { x1, half_width }, { x0, half_width } };
    fill_shape(pose, color, corners, 4);
}

/* Fills the robot's outline. ponytail: looks only. Collisions still use the full rectangle. */
static void fill_body(const pose_t *pose, uint8_t color, uint8_t shape, int hx, int hy)
{
    if (shape == SHAPE_CHAMFERED) {
        const int cut = PART(6);
        const int corners[6][2] = {
            { hx, -hy }, { hx, hy }, { cut - hx, hy }, { -hx, hy - cut }, { -hx, cut - hy }, { cut - hx, -hy },
        };
        fill_shape(pose, color, corners, 6);
    } else if (shape == SHAPE_TRAPEZOID) {
        const int rear = hy * 3 / 4;
        const int corners[4][2] = { { hx, -hy }, { hx, hy }, { -hx, rear }, { -hx, -rear } };
        fill_shape(pose, color, corners, 4);
    } else if (shape == SHAPE_ROUND) {
        const int x = hy - hx, a = hy * 3 / 8, b = hy * 7 / 10, c = hy * 15 / 16, front = hy * 17 / 20;
        const int corners[8][2] = {
            { hx, -front }, { hx, front }, { x, hy }, { x - b, b }, { x - c, a },
            { x - c, -a }, { x - b, -b }, { x, -hy },
        };
        fill_shape(pose, color, corners, 8);
    } else {
        fill_bar(pose, color, -hx, hx, hy);
    }
}

/* 3x5 letters, small enough to fit a team number on a robot even at 1x. Rows from the top, 3 bits each. */
static const uint16_t digits[10] = {
    075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717,
};
static const uint16_t letters[26] = {
    025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227, 011152, 055655, 044447, 057755,
    065555, 025552, 065644, 025563, 065655, 034216, 072222, 055557, 055552, 055775, 055255, 055222, 071247,
};

static uint8_t team_size(const view_t *view)
{
    return view->zoom ? 2 : 1;
}

static int team_width(const char *team, uint8_t size)
{
    return ((int)strlen(team) * 4 - 1) * size;
}

/* Only teams that start with a digit: the others are names. VEX teams end with a letter. */
static void draw_team(const char *team, uint8_t size, int cx, int cy)
{
    if (*team < '0' || *team > '9')
        return;
    const int width = team_width(team, size);
    int x = cx - width / 2;
    const int y = cy - 5 * size / 2;

    fill(C_BG, x - 1, y - 1, width + 2, 5 * size + 2); /* keeps it readable where it is wider than the robot */
    gfx_SetColor(C_INK);
    for (; *team; team++, x += 4 * size) {
        uint16_t bits = *team <= '9' ? digits[*team - '0'] : letters[(*team - 'A') % 26];
        for (int8_t row = 4; row >= 0; row--)
            for (int8_t column = 2; column >= 0; column--, bits >>= 1)
                if (bits & 1)
                    gfx_FillRectangle(x + column * size, y + row * size, size, size);
    }
}

#define INTAKE_REACH PART(9) /* past the bumper. Teams that publish it reach 8 to 12 in */
#define ARROW_REACH  PART(15)

/* Alliance-coloured bumpers, green or gold inside, the intake and an arrow at the front,
   the shooter at the rear (a disc for a turret, a bar for a fixed drum), and the team number. */
static void draw_at(const view_t *view, const robot_t *robot, int x, int y)
{
    const robot_spec_t *spec = robot->spec;
    const int hx = spec->length * FIELD_UNITS(0.5), hy = spec->width * FIELD_UNITS(0.5);
    const int in_x = hx - PART(3.5), in_y = hy - PART(3.5); /* inside the bumpers */
    const int intake = hx + INTAKE_REACH;
    const int arrow[3][2] = { { hx, -PART(8) }, { hx, PART(8) }, { hx + ARROW_REACH, 0 } };
    const angle_t angle = drawn_angle(robot);
    const pose_t pose = { view, x, y, trig_cos(angle), trig_sin(angle) };

    fill_bar(&pose, C_METAL, hx, intake, in_y);
    fill_bar(&pose, C_LINE, hx, intake - PART(3), in_y - PART(2));
    fill_body(&pose, robot->alliance == ALLIANCE_RED ? C_RED : C_BLUE, spec->shape, hx, hy);
    fill_body(&pose, robot_gold(robot) ? C_GOLD : C_GREEN, spec->shape, in_x, in_y);
    if (spec->turrets) {
        const int ahead = spec->turret_x * FIELD_UNITS(1), aside = spec->turret_y * FIELD_UNITS(1);
        const int centres[2][2] = { { ahead, aside }, { ahead, -aside } };
        int p[2][2];
        robot_points(&pose, centres, p, spec->turrets);
        gfx_SetColor(C_DISC);
        for (uint8_t i = 0; i < spec->turrets; i++)
            gfx_FillCircle(p[i][0], p[i][1], 3 << view->zoom);
    } else {
        fill_bar(&pose, C_DISC, PART(1) - in_x, PART(5) - in_x, in_y - PART(2));
    }
    fill_shape(&pose, C_INK, arrow, 3);
    draw_team(spec->team, team_size(view), x, y);
}

/* Pixels from the robot's centre to the edges of what it covers. */
static void robot_reach(const view_t *view, const robot_t *robot, int *reach_x, int *reach_y)
{
    const int front = robot->spec->length * FIELD_UNITS(0.5) + ARROW_REACH, side = robot->spec->width * FIELD_UNITS(0.5);
    const angle_t angle = drawn_angle(robot);
    const int c = abs(trig_cos(angle)), s = abs(trig_sin(angle));

    *reach_x = view_length(view, (front * c + side * s) >> 8) + 2;
    *reach_y = view_length(view, (front * s + side * c) >> 8) + 2;
    const int team = team_width(robot->spec->team, team_size(view)) / 2 + 3;
    if (*reach_x < team) /* the team number can stick out */
        *reach_x = team;
}

area_t robot_area(const view_t *view, const robot_t *robot)
{
    const int x = view_screen_x(view, robot->body.x >> 8), y = view_screen_y(view, robot->body.y >> 8);
    int reach_x, reach_y;
    robot_reach(view, robot, &reach_x, &reach_y);
    return (area_t){ x - reach_x, y - reach_y, x + reach_x + 1, y + reach_y + 1 };
}

#define PICTURE_SIDE 155 /* the largest robot, turned 45 degrees, at 4x */

/* What the saved picture shows. */
typedef struct {
    const robot_spec_t *spec; /* NULL = nothing */
    angle_t angle;
    uint8_t zoom, alliance;
    bool gold;
} look_t;

/* It is read from the screen behind the spare bytes, then packed towards the front: drawing a packed one skips what is
   see-through. Packing adds 2 bytes for each run of pixels, and no row of a robot has more than 6. */
#define PICTURE_SPARE (PICTURE_SIDE * 12)
static uint8_t picture[PICTURE_SPARE + 2 + PICTURE_SIDE * PICTURE_SIDE];
static look_t pictured;

static look_t look_of(const view_t *view, const robot_t *robot)
{
    return (look_t){ robot->spec, drawn_angle(robot), view->zoom, robot->alliance, robot_gold(robot) };
}

static bool same_look(const look_t *a, const look_t *b)
{
    return a->spec == b->spec && a->angle == b->angle && a->zoom == b->zoom && a->alliance == b->alliance && a->gold == b->gold;
}

/* Keeps an area of `length` pixels between two limits. */
static int fit(int start, int length, int low, int high)
{
    if (start < low)
        return low;
    return start + length > high ? high - length : start;
}

bool robot_prepare(const view_t *view, const robot_t *robot, area_t *area)
{
    static look_t last;
    const look_t look = look_of(view, robot);
    const bool steady = same_look(&look, &last);
    int reach_x, reach_y;

    last = look;
    if (!steady || same_look(&look, &pictured))
        return false;
    robot_reach(view, robot, &reach_x, &reach_y);
    const int width = 2 * reach_x + 1, height = 2 * reach_y + 1;
    if (width > PICTURE_SIDE || height > PICTURE_SIDE)
        return false;

    /* Drawn where it fits completely, which may not be where the robot is. */
    *area = robot_area(view, robot);
    area->x0 = fit(area->x0, width, 0, VIEW_WIDTH);
    area->y0 = fit(area->y0, height, VIEW_TOP, VIEW_BOTTOM);
    area->x1 = area->x0 + width;
    area->y1 = area->y0 + height;
    fill(C_CLEAR, area->x0, area->y0, width, height);
    draw_at(view, robot, area->x0 + reach_x, area->y0 + reach_y);
    gfx_sprite_t *sprite = (gfx_sprite_t *)(picture + PICTURE_SPARE);
    sprite->width = width;
    sprite->height = height;
    gfx_GetSprite(sprite, area->x0, area->y0);
    gfx_ConvertToRLETSprite(sprite, (gfx_rletsprite_t *)picture);
    pictured = look;
    return true;
}

void robot_draw(const view_t *view, const robot_t *robot)
{
    const look_t look = look_of(view, robot);
    if (same_look(&look, &pictured)) {
        const area_t area = robot_area(view, robot);
        gfx_RLETSprite((const gfx_rletsprite_t *)picture, area.x0, area.y0);
    } else {
        draw_at(view, robot, view_screen_x(view, robot->body.x >> 8), view_screen_y(view, robot->body.y >> 8));
    }
}
