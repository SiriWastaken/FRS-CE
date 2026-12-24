#include "fuel.h"

#include <stdlib.h>

#define RADIUS       FIELD_UNITS(2.955) /* 5.91 in across, manual 5.10 */
#define OPENING      FIELD_UNITS(20.85) /* hub opening, centre to flat */
#define INTAKE_DEPTH FIELD_UNITS(7.5)   /* more than a robot travels in one step */
#define BUMPER       FIELD_UNITS(3.5)   /* the intake is as wide as the frame inside the bumpers */
#define EXIT_STEPS   2                  /* between fuel leaving a hub */
#define STOP_SPEED   256

int fuel_random(fuel_t *fuel, int limit)
{
    uint16_t s = fuel->seed;
    s ^= (unsigned)s << 7;
    s ^= s >> 9;
    s ^= (unsigned)s << 8;
    fuel->seed = s;
    return s % limit;
}

static uint16_t *cell_of(fuel_t *fuel, int x, int y)
{
    return &fuel->cells[FUEL_COLUMN(y)][FUEL_COLUMN(x)];
}

/* Puts resting fuel at a position and files it in that cell. */
static void file_ground(fuel_t *fuel, uint16_t i, int x, int y)
{
    uint16_t *cell = cell_of(fuel, x, y);
    fuel->ground[i] = (fuel_ground_t){ x, y };
    fuel->next[i] = *cell;
    *cell = i;
}

static void add_ground(fuel_t *fuel, int x, int y)
{
    file_ground(fuel, fuel->ground_count++, x, y);
}

/* The link that points at a fuel in its cell. */
static uint16_t *link_to(fuel_t *fuel, uint16_t i)
{
    uint16_t *link = cell_of(fuel, fuel->ground[i].x, fuel->ground[i].y);
    while (*link != i)
        link = &fuel->next[*link];
    return link;
}

/* Removes the fuel that `link` points at and moves the last one into its place. Returns the link to carry on from. */
static uint16_t *remove_ground(fuel_t *fuel, uint16_t *link)
{
    const uint16_t i = *link, last = --fuel->ground_count;

    *link = fuel->next[i];
    if (i == last)
        return link;
    *link_to(fuel, last) = i;
    fuel->ground[i] = fuel->ground[last];
    fuel->next[i] = fuel->next[last];
    return link == &fuel->next[last] ? &fuel->next[i] : link;
}

/* Adds a block of fuel centred on a point, slightly out of line as on a real field. */
static void add_block(fuel_t *fuel, int cx, int cy, uint8_t columns, uint8_t rows)
{
    const int pitch = FIELD_UNITS(5.91);
    for (uint8_t i = 0; i < columns; i++)
        for (uint8_t j = 0; j < rows; j++)
            add_ground(fuel, cx + (2 * i - columns + 1) * pitch / 2 + fuel_random(fuel, 7) - 3,
                       cy + (2 * j - rows + 1) * pitch / 2 + fuel_random(fuel, 7) - 3);
}

void fuel_clear(fuel_t *fuel)
{
    fuel->ground_count = 0;
    for (uint8_t row = 0; row < FUEL_ROWS; row++)
        for (uint8_t column = 0; column < FUEL_COLUMNS; column++)
            fuel->cells[row][column] = FUEL_NONE;
}

void fuel_reset(fuel_t *fuel)
{
    const int depot_x = FIELD_UNITS(12), depot_y = FIELD_UNITS(234.775);
    /* Half of a 12 x 34 block, plus half of the 2 in gap its divider leaves. */
    const int half = FIELD_UNITS(17 * 5.91 / 2 + 1);

    fuel_clear(fuel);
    fuel->moving_count = 0;
    fuel->hub_queue[0] = fuel->hub_queue[1] = 0;
    fuel->hub_timer = 0;
    if (!fuel->seed)
        fuel->seed = 610;
    add_block(fuel, FIELD_LENGTH / 2, FIELD_WIDTH / 2 - half, 12, 17);
    add_block(fuel, FIELD_LENGTH / 2, FIELD_WIDTH / 2 + half, 12, 17);
    for (uint8_t i = 0; i < 8; i++)
        remove_ground(fuel, link_to(fuel, fuel->ground_count - 1));
    add_block(fuel, depot_x, depot_y, 4, 6);
    add_block(fuel, FIELD_LENGTH - depot_x, FIELD_WIDTH - depot_y, 4, 6);
}

bool fuel_launch(fuel_t *fuel, int x, int y, int vx, int vy, uint8_t flight)
{
    if (fuel->moving_count == FUEL_MAX_MOVING)
        return false;
    fuel->moving[fuel->moving_count++] = (fuel_moving_t){ x, y, vx, vy, flight };
    return true;
}

/* Keeps a point inside the walls and out of the structures. Returns true if it had to move. */
static bool contain(const box_t *solids, int *x, int *y)
{
    int old_x = *x, old_y = *y;

    for (uint8_t i = 0; i < FUEL_SOLIDS; i++) {
        const box_t *solid = &solids[i];
        int dx = *x - solid->x, dy = *y - solid->y;
        int in_x = solid->hx + RADIUS - abs(dx), in_y = solid->hy + RADIUS - abs(dy);
        if (in_x <= 0 || in_y <= 0)
            continue;
        if (in_x < in_y)
            *x += dx < 0 ? -in_x : in_x;
        else
            *y += dy < 0 ? -in_y : in_y;
    }
    if (*x < RADIUS)
        *x = RADIUS;
    if (*x > FIELD_LENGTH - RADIUS)
        *x = FIELD_LENGTH - RADIUS;
    if (*y < RADIUS)
        *y = RADIUS;
    if (*y > FIELD_WIDTH - RADIUS)
        *y = FIELD_WIDTH - RADIUS;
    return *x != old_x || *y != old_y;
}

typedef enum { TOUCH_NONE, TOUCH_TAKEN, TOUCH_PUSHED } touch_t;

/* Tests one fuel against a robot, moving it out of the way if it is not taken. */
static touch_t touch(const box_t *robot, bool room, int *x, int *y)
{
    int dx = *x - robot->x, dy = *y - robot->y;
    int along = (dx * robot->c + dy * robot->s) >> 8;
    int across = (dy * robot->c - dx * robot->s) >> 8;
    int in_x = robot->hx + RADIUS - abs(along), in_y = robot->hy + RADIUS - abs(across);

    if (in_x <= 0 || in_y <= 0)
        return TOUCH_NONE;
    if (room && along > robot->hx - INTAKE_DEPTH && abs(across) < robot->hy - BUMPER)
        return TOUCH_TAKEN;
    if (in_x < in_y)
        along += along < 0 ? -in_x : in_x;
    else
        across += across < 0 ? -in_y : in_y;
    *x = robot->x + ((along * robot->c - across * robot->s) >> 8);
    *y = robot->y + ((along * robot->s + across * robot->c) >> 8);
    return TOUCH_PUSHED;
}

/* fuel_sweep for the resting fuel in one cell. Pushed fuel can move to a cell that is swept later, which is harmless. */
static uint8_t sweep_cell(fuel_t *fuel, uint16_t *link, const box_t *robot, uint8_t room, const box_t *solids)
{
    const int reach = box_reach(robot) + RADIUS;
    const int16_t left = robot->x - reach, right = robot->x + reach, bottom = robot->y - reach, top = robot->y + reach;
    uint8_t taken = 0;

    while (*link != FUEL_NONE) {
        const uint16_t i = *link;
        const fuel_ground_t *ball = &fuel->ground[i];
        int x = ball->x, y = ball->y;
        touch_t result = ball->x < left || ball->x > right || ball->y < bottom || ball->y > top
                             ? TOUCH_NONE : touch(robot, taken < room, &x, &y);
        if (result == TOUCH_TAKEN) {
            taken++;
            link = remove_ground(fuel, link);
            continue;
        }
        if (result == TOUCH_PUSHED) {
            contain(solids, &x, &y);
            if (cell_of(fuel, x, y) != cell_of(fuel, ball->x, ball->y)) {
                *link = fuel->next[i];
                file_ground(fuel, i, x, y);
                continue;
            }
            fuel->ground[i] = (fuel_ground_t){ x, y };
        }
        link = &fuel->next[i];
    }
    return taken;
}

uint8_t fuel_sweep(fuel_t *fuel, const box_t *robot, uint8_t room, bool moved, const box_t *solids)
{
    const int reach = box_reach(robot) + RADIUS;
    const int left = robot->x - reach, right = robot->x + reach;
    const int bottom = robot->y - reach, top = robot->y + reach;
    uint8_t taken = 0;

    if (moved) {
        const uint8_t column0 = FUEL_COLUMN(left > 0 ? left : 0), column1 = FUEL_COLUMN(right < FIELD_LENGTH ? right : FIELD_LENGTH);
        const uint8_t row0 = FUEL_COLUMN(bottom > 0 ? bottom : 0), row1 = FUEL_COLUMN(top < FIELD_WIDTH ? top : FIELD_WIDTH);
        for (uint8_t row = row0; row <= row1; row++)
            for (uint8_t column = column0; column <= column1; column++)
                taken += sweep_cell(fuel, &fuel->cells[row][column], robot, room - taken, solids);
    }

    for (uint8_t i = 0; i < fuel->moving_count;) {
        fuel_moving_t *ball = &fuel->moving[i];
        int x = ball->x >> 8, y = ball->y >> 8;
        i++;
        if (ball->flight || x < left || x > right || y < bottom || y > top)
            continue;
        touch_t result = touch(robot, taken < room, &x, &y);
        if (result == TOUCH_TAKEN) {
            taken++;
            *ball = fuel->moving[--fuel->moving_count];
            i--;
        } else if (result == TOUCH_PUSHED) {
            contain(solids, &x, &y);
            *ball = (fuel_moving_t){ x << 8, y << 8, 0, 0, 0 };
        }
    }
    return taken;
}

/* The hub that fuel landing here goes into, or -1. The net behind each hub (manual 5.4)
   stops fuel coming from the neutral zone side. */
static int8_t hub_at(int x, int y, int vx)
{
    const int hub_x = FIELD_UNITS(182.11);
    int dy = abs(y - FIELD_WIDTH / 2);
    int blue = abs(x - hub_x), red = abs(x - (FIELD_LENGTH - hub_x));
    int dx = blue < red ? blue : red;

    if (dx >= OPENING || dy >= OPENING || dx * dx + dy * dy >= OPENING * OPENING)
        return -1;
    if (blue < red)
        return vx > 0 ? ALLIANCE_BLUE : -1;
    return vx < 0 ? ALLIANCE_RED : -1;
}

/* Scored fuel rolls out of one of four exits into the neutral zone. */
static void empty_hubs(fuel_t *fuel)
{
    if (fuel->hub_timer) {
        fuel->hub_timer--;
        return;
    }
    fuel->hub_timer = EXIT_STEPS - 1;
    for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++) {
        if (!fuel->hub_queue[a])
            continue;
        int x = FIELD_UNITS(182.11 + 23.5) + RADIUS;
        int y = FIELD_WIDTH / 2 + (2 * fuel_random(fuel, 4) - 3) * FIELD_UNITS(5.9);
        int vx = 4000 + fuel_random(fuel, 5000), vy = fuel_random(fuel, 6001) - 3000; /* 60 to 140 in/s */
        if (a == ALLIANCE_RED) {
            x = FIELD_LENGTH - x;
            vx = -vx;
        }
        if (fuel_launch(fuel, x << 8, y << 8, vx, vy, 0))
            fuel->hub_queue[a]--;
    }
}

void fuel_step(fuel_t *fuel, const box_t *solids, uint8_t scored[2])
{
    for (uint8_t i = 0; i < fuel->moving_count;) {
        fuel_moving_t *ball = &fuel->moving[i];
        bool gone = false;

        ball->x += ball->vx;
        ball->y += ball->vy;
        if (ball->flight > 1) {
            ball->flight--;
            i++;
            continue;
        }

        int x = ball->x >> 8, y = ball->y >> 8;
        if (ball->flight) {
            int8_t hub = hub_at(x, y, ball->vx);
            if (hub >= 0) {
                scored[hub]++;
                fuel->hub_queue[hub]++;
                gone = true;
            }
            ball->flight = 0; /* missed: bounces on at a quarter of its speed */
            ball->vx /= 4;
            ball->vy /= 4;
        } else {
            ball->vx -= ball->vx / 16;
            ball->vy -= ball->vy / 16;
        }
        if (!gone) {
            bool blocked = contain(solids, &x, &y);
            if (blocked || abs(ball->vx) + abs(ball->vy) < STOP_SPEED) {
                add_ground(fuel, x, y);
                gone = true;
            }
        }
        if (gone)
            *ball = fuel->moving[--fuel->moving_count];
        else
            i++;
    }
    empty_hubs(fuel);
}
