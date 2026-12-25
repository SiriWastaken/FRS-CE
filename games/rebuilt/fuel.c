#include "fuel.h"

#include <stdlib.h>
#include <string.h>

#define RADIUS       FIELD_UNITS(2.955) /* 5.91 in across, manual 5.10 */
#define OPENING      FIELD_UNITS(20.85) /* hub opening, centre to flat */
#define INTAKE_DEPTH FIELD_UNITS(7.5)   /* more than a robot travels between two sweeps */
#define BUMPER       FIELD_UNITS(3.5)   /* the intake is as wide as the frame inside the bumpers */
#define EXIT_STEPS   1                  /* between fuel leaving a hub */
#define STOP_SPEED   512

int fuel_random(fuel_t *fuel, int limit)
{
    uint16_t s = fuel->seed;
    s ^= (unsigned)s << 7;
    s ^= s >> 9;
    s ^= (unsigned)s << 8;
    fuel->seed = s;
    return s % limit;
}

int fuel_tile_x(uint8_t column) { return FUEL_X0 + column * FUEL_TILE; }
int fuel_tile_y(uint8_t row)    { return FUEL_Y0 + row * FUEL_TILE; }

/* n / 96, for n from 0 to 8191. The compiler's division is far slower. */
static uint8_t by_tile(int n)
{
    return ((uint8_t)(n >> 5) * 171) >> 9;
}

static uint8_t column_of(int x)
{
    if (x <= FUEL_X0)
        return 0;
    uint8_t column = by_tile(x - FUEL_X0);
    return column < FUEL_COLUMNS ? column : FUEL_COLUMNS - 1;
}

static uint8_t row_of(int y)
{
    if (y <= FUEL_Y0)
        return 0;
    uint8_t row = by_tile(y - FUEL_Y0);
    return row < FUEL_ROWS ? row : FUEL_ROWS - 1;
}

static int centre_x(uint8_t column) { return fuel_tile_x(column) + FUEL_TILE / 2; }
static int centre_y(uint8_t row)    { return fuel_tile_y(row) + FUEL_TILE / 2; }

/* The tile nearest to a point that can take more fuel. Nearly always the one it is in. */
static uint8_t *open_tile(fuel_t *fuel, int x, int y)
{
    const uint8_t column = column_of(x), row = row_of(y);
    uint8_t *best = &fuel->tiles[row][column];

    if (*best < FUEL_TILE_MAX)
        return best;
    best = NULL;
    /* Ring by ring. It ends, because the field can hold far more fuel than there is. */
    for (int8_t ring = 1; !best; ring++) {
        int nearest = 0;
        for (int8_t r = row - ring; r <= row + ring; r++) {
            const int8_t step = r == row - ring || r == row + ring ? 1 : 2 * ring;
            if (r < 0 || r >= FUEL_ROWS)
                continue;
            for (int8_t c = column - ring; c <= column + ring; c += step) {
                if (c < 0 || c >= FUEL_COLUMNS || fuel->tiles[r][c] >= FUEL_TILE_MAX)
                    continue;
                int distance = abs(centre_x(c) - x) + abs(centre_y(r) - y);
                if (!best || distance < nearest) {
                    best = &fuel->tiles[r][c];
                    nearest = distance;
                }
            }
        }
    }
    return best;
}

/* Lays `count` fuel to rest at a point. */
static void settle(fuel_t *fuel, int x, int y, uint8_t count)
{
    fuel->version++;
    while (count) {
        uint8_t *tile = open_tile(fuel, x, y);
        uint8_t fits = FUEL_TILE_MAX - *tile;
        if (fits > count)
            fits = count;
        *tile += fits;
        count -= fits;
    }
}

/* Adds a block of fuel centred on a point, up to `limit`. */
static void add_block(fuel_t *fuel, int cx, int cy, uint8_t columns, uint8_t rows, uint8_t limit)
{
    const int pitch = FIELD_UNITS(5.91);
    for (uint8_t i = 0; i < columns; i++)
        for (uint8_t j = 0; j < rows && limit; j++, limit--)
            settle(fuel, cx + (2 * i - columns + 1) * pitch / 2, cy + (2 * j - rows + 1) * pitch / 2, 1);
}

void fuel_clear(fuel_t *fuel)
{
    fuel->version++;
    for (uint8_t row = 0; row < FUEL_ROWS; row++)
        for (uint8_t column = 0; column < FUEL_COLUMNS; column++)
            if (fuel->tiles[row][column] != FUEL_BLOCKED)
                fuel->tiles[row][column] = 0;
}

/* Closes the tiles whose middle fuel cannot reach. */
static void block_tiles(fuel_t *fuel, const box_t *solids)
{
    memset(fuel->tiles, 0, sizeof fuel->tiles);
    for (const box_t *solid = solids; solid < solids + FUEL_SOLIDS; solid++) {
        const int hx = solid->hx + RADIUS, hy = solid->hy + RADIUS;
        const uint8_t column1 = column_of(solid->x + hx), row1 = row_of(solid->y + hy);
        for (uint8_t row = row_of(solid->y - hy); row <= row1; row++)
            for (uint8_t column = column_of(solid->x - hx); column <= column1; column++)
                if (abs(centre_x(column) - solid->x) < hx && abs(centre_y(row) - solid->y) < hy)
                    fuel->tiles[row][column] = FUEL_BLOCKED;
    }
}

void fuel_reset(fuel_t *fuel, const box_t *solids)
{
    const int depot_x = FIELD_UNITS(12), depot_y = FIELD_UNITS(234.775);
    /* Half of a 12 x 34 block, plus half of the 2 in gap its divider leaves. */
    const int half = FIELD_UNITS(17 * 5.91 / 2 + 1);

    block_tiles(fuel, solids);
    fuel->moving_count = 0;
    fuel->hub_queue[0] = fuel->hub_queue[1] = 0;
    fuel->hub_timer = 0;
    if (!fuel->seed)
        fuel->seed = 610;
    add_block(fuel, FIELD_LENGTH / 2, FIELD_WIDTH / 2 - half, 12, 17, 204);
    add_block(fuel, FIELD_LENGTH / 2, FIELD_WIDTH / 2 + half, 12, 17, 204 - 8);
    add_block(fuel, depot_x, depot_y, 4, 6, 24);
    add_block(fuel, FIELD_LENGTH - depot_x, FIELD_WIDTH - depot_y, 4, 6, 24);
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

    /* Most rolling fuel is between the hubs, where there is nothing to hit. */
    const bool open = old_x > FIELD_UNITS(210) && old_x < FIELD_LENGTH - FIELD_UNITS(210);
    for (uint8_t i = 0; i < FUEL_SOLIDS && !open; i++) {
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

/* fuel_sweep for the fuel in one tile. A tile is swept as a whole, as if all its fuel lay in the middle. */
static uint8_t sweep_tile(fuel_t *fuel, uint8_t row, uint8_t column, const box_t *robot, uint8_t room, const box_t *solids)
{
    uint8_t *tile = &fuel->tiles[row][column], count = *tile, taken = 0;
    int x = centre_x(column), y = centre_y(row);
    touch_t result = touch(robot, room, &x, &y);

    if (result == TOUCH_NONE)
        return 0;
    if (result == TOUCH_TAKEN) {
        taken = count < room ? count : room;
        *tile = count -= taken;
        fuel->version++;
        if (!count)
            return taken;
        touch(robot, false, &x, &y); /* the rest is pushed */
    }

    /* On, the way it is pushed, to the first tile that the robot does not touch. Fuel squeezed against a wall or a
       structure slips out along it instead. If there is no room at all it stays, under the bumper. */
    static const int8_t path[][2] = { /* tiles outward, tiles along the robot's side */
        { 0, 0 }, { 1, 0 }, { 2, 0 }, { 0, 1 }, { 0, -1 }, { 0, 2 }, { 0, -2 }, { 0, 3 }, { 0, -3 },
    };
    int step_x = x - centre_x(column), step_y = y - centre_y(row);
    const int longest = abs(step_x) > abs(step_y) ? abs(step_x) : abs(step_y);
    if (!longest)
        return taken;
    step_x = step_x * FUEL_TILE / longest;
    step_y = step_y * FUEL_TILE / longest;
    for (uint8_t i = 0; i < sizeof path / sizeof *path; i++) {
        int to_x = x + path[i][0] * step_x - path[i][1] * step_y, to_y = y + path[i][0] * step_y + path[i][1] * step_x;
        contain(solids, &to_x, &to_y);
        const uint8_t to_row = row_of(to_y), to_column = column_of(to_x);
        int middle_x = centre_x(to_column), middle_y = centre_y(to_row);
        if (fuel->tiles[to_row][to_column] < FUEL_TILE_MAX && touch(robot, false, &middle_x, &middle_y) == TOUCH_NONE) {
            *tile = 0;
            settle(fuel, to_x, to_y, count);
            break;
        }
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
        const uint8_t column0 = column_of(left), column1 = column_of(right), row1 = row_of(top);
        for (uint8_t row = row_of(bottom); row <= row1; row++)
            for (uint8_t column = column0; column <= column1; column++) {
                const uint8_t count = fuel->tiles[row][column];
                if (count && count != FUEL_BLOCKED)
                    taken += sweep_tile(fuel, row, column, robot, room - taken, solids);
            }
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
        int vx = 8000 + fuel_random(fuel, 10000), vy = fuel_random(fuel, 12001) - 6000; /* 60 to 140 in/s */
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
            ball->vx -= ball->vx / 8;
            ball->vy -= ball->vy / 8;
        }
        if (!gone) {
            bool blocked = contain(solids, &x, &y);
            if (blocked || abs(ball->vx) + abs(ball->vy) < STOP_SPEED) {
                settle(fuel, x, y, 1);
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
