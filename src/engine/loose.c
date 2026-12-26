#include "loose.h"

#include <stddef.h>
#include <stdlib.h>

#include "aim.h"
#include "field.h"

#define SLOW (1024 / SIM_STEPS_PER_SECOND) /* position units per step: slower than this it stops */

#define for_each(piece, loose) for (piece_t *piece = (loose)->piece; piece < (loose)->piece + (loose)->count; piece++)

static bool on_carpet(const piece_t *piece)
{
    return piece->state == PIECE_RESTING || piece->state == PIECE_ROLLING;
}

bool loose_launch(const loose_t *loose, uint8_t kind, int x, int y, int dx, int dy, int speed, bool scores)
{
    for_each(piece, loose) {
        if (piece->state != PIECE_NONE)
            continue;
        const uint8_t flight = distance_to(dx, dy) / speed + 1;
        *piece = (piece_t){ .state = scores ? PIECE_SCORING : PIECE_FLYING, .flight = flight, .kind = kind,
                            .x = x, .y = y, .vx = (dx << 8) / flight, .vy = (dy << 8) / flight };
        return true;
    }
    return false;
}

piece_t *loose_touch(const loose_t *loose, const box_t *robot, uint8_t wanted)
{
    piece_t *taken = NULL;

    for_each(piece, loose) {
        const piece_kind_t *kind = &loose->kinds[piece->kind];
        if (!on_carpet(piece) || kind->heavy)
            continue;
        const int reach_x = robot->hx + kind->radius, reach_y = robot->hy + kind->radius, reach = reach_x + reach_y;
        const int dx = (piece->x >> 8) - robot->x, dy = (piece->y >> 8) - robot->y;
        if (abs(dx) >= reach || abs(dy) >= reach)
            continue;
        /* In the robot's own frame: ahead is towards its front. */
        const int ahead = (dx * robot->c + dy * robot->s) >> 8, aside = (dy * robot->c - dx * robot->s) >> 8;
        const int deep_x = reach_x - abs(ahead), deep_y = reach_y - abs(aside);
        if (deep_x <= 0 || deep_y <= 0)
            continue;
        if (!taken && wanted >> piece->kind & 1 && ahead > robot->hx - FIELD_UNITS(4) && abs(aside) < robot->hy - FIELD_UNITS(2)) {
            piece->state = PIECE_NONE;
            taken = piece;
            continue;
        }
        /* Out by the shortest way, and it keeps going a little. */
        int nx = robot->c, ny = robot->s, deep = deep_x;
        if (deep_y < deep_x)
            nx = -robot->s, ny = robot->c, deep = deep_y;
        if ((deep_y < deep_x ? aside : ahead) < 0)
            nx = -nx, ny = -ny;
        piece->x += nx * deep;
        piece->y += ny * deep;
        piece->vx = nx * (deep / 2);
        piece->vy = ny * (deep / 2);
        piece->state = PIECE_ROLLING;
    }
    return taken;
}

/* Off the outer walls. Returns true if it touched one. */
static bool bounce(int *position, int *speed, int radius, int size)
{
    const int low = radius << 8, high = (size - radius) << 8;
    if (*position >= low && *position <= high)
        return false;
    *position = *position < low ? low : high;
    *speed = -*speed / 2;
    return true;
}

static bool off_walls(piece_t *piece, int radius)
{
    const bool wall = bounce(&piece->x, &piece->vx, radius, FIELD_LENGTH);
    return bounce(&piece->y, &piece->vy, radius, FIELD_WIDTH) || wall;
}

/* Moves a piece out of the structures it touches. Returns true if there were any. */
static bool leave_solids(piece_t *piece, int size, const box_t *solids, uint8_t count)
{
    box_t box = { piece->x >> 8, piece->y >> 8, size, size, 256, 0 };
    contact_t hit;
    bool touched = false;

    for (const box_t *solid = solids; solid < solids + count; solid++) {
        const int reach = box_reach(solid) + size * 3 / 2;
        if (abs(box.x - solid->x) >= reach || abs(box.y - solid->y) >= reach || !boxes_collide(&box, solid, &hit))
            continue;
        touched = true;
        piece->x += hit.nx * hit.depth;
        piece->y += hit.ny * hit.depth;
        box.x = piece->x >> 8;
        box.y = piece->y >> 8;
    }
    return touched;
}

bool loose_shove(const loose_t *loose, body_t *body, box_t *robot, const box_t *solids, uint8_t solid_count)
{
    bool any = false;

    for_each(piece, loose) {
        const int size = loose->kinds[piece->kind].hit, reach = box_reach(robot) + size * 3 / 2;
        if (!on_carpet(piece) || !loose->kinds[piece->kind].heavy)
            continue;
        box_t box = { piece->x >> 8, piece->y >> 8, size, size, 256, 0 };
        contact_t hit;
        if (abs(box.x - robot->x) >= reach || abs(box.y - robot->y) >= reach || !boxes_collide(&box, robot, &hit))
            continue;
        const int x = piece->x, y = piece->y;
        piece->x += hit.nx * hit.depth;
        piece->y += hit.ny * hit.depth;
        for (uint8_t pass = 0; pass < 2; pass++) { /* it may be in a corner */
            leave_solids(piece, size, solids, solid_count);
            off_walls(piece, size);
        }
        piece->vx = piece->vy = 0;
        any |= piece->x != x || piece->y != y;
        box.x = piece->x >> 8;
        box.y = piece->y >> 8;
        drive_collide_one(body, robot, &box); /* only if it could not get out of the way */
    }
    return any;
}

static void roll(piece_t *piece, const piece_kind_t *kind, const box_t *solids, uint8_t count)
{
    if (leave_solids(piece, kind->hit, solids, count)) {
        piece->vx = piece->vy = 0;
        if (leave_solids(piece, kind->hit, solids, count)) { /* caught between two: work it out towards the middle of the field */
            piece->x += piece->x < FIELD_LENGTH / 2 << 8 ? FIELD_UNITS(4) << 8 : -(FIELD_UNITS(4) << 8);
            return;
        }
    }
    const bool wall = off_walls(piece, kind->radius);
    piece->vx -= piece->vx * 4 / SIM_STEPS_PER_SECOND;
    piece->vy -= piece->vy * 4 / SIM_STEPS_PER_SECOND;
    if (!wall && abs(piece->vx) < SLOW && abs(piece->vy) < SLOW)
        piece->state = PIECE_RESTING;
}

void loose_step(const loose_t *loose, const box_t *solids, uint8_t solid_count, uint8_t *scored)
{
    for_each(piece, loose) {
        if (piece->state <= PIECE_RESTING || piece->state == PIECE_CARRIED)
            continue;
        piece->x += piece->vx;
        piece->y += piece->vy;
        if (piece->state == PIECE_ROLLING) {
            roll(piece, &loose->kinds[piece->kind], solids, solid_count);
        } else if (!--piece->flight) {
            if (piece->state == PIECE_SCORING) {
                piece->state = PIECE_NONE;
                scored[piece->kind]++;
            } else {
                piece->state = PIECE_ROLLING;
                piece->vx /= 4;
                piece->vy /= 4;
            }
        }
    }
}

void loose_carry(piece_t *piece, const body_t *body, int ahead)
{
    piece->state = PIECE_CARRIED;
    piece->x = body->x + ahead * trig_cos(body->heading);
    piece->y = body->y + ahead * trig_sin(body->heading);
    piece->vx = piece->vy = 0;
}

piece_t *loose_reach(const loose_t *loose, const body_t *body, int ahead, int reach)
{
    const int x = (body->x + ahead * trig_cos(body->heading)) >> 8, y = (body->y + ahead * trig_sin(body->heading)) >> 8;
    piece_t *nearest = NULL;

    for_each(piece, loose) {
        const int distance = distance_to((piece->x >> 8) - x, (piece->y >> 8) - y);
        if (on_carpet(piece) && loose->kinds[piece->kind].heavy && distance < reach) {
            reach = distance;
            nearest = piece;
        }
    }
    return nearest;
}

uint8_t loose_in_area(const loose_t *loose, uint8_t kind, const field_rect_t *area)
{
    uint8_t count = 0;
    for_each(piece, loose) {
        const int x = piece->x >> 8, y = piece->y >> 8;
        count += on_carpet(piece) && piece->kind == kind && x >= area->x0 && x < area->x1 && y >= area->y0 && y < area->y1;
    }
    return count;
}

bool loose_moving(const loose_t *loose)
{
    for_each(piece, loose)
        if (piece->state > PIECE_RESTING && piece->state != PIECE_CARRIED)
            return true;
    return false;
}
