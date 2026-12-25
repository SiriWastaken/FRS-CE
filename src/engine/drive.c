#include "drive.h"

#include <stdlib.h>

#include "field.h"

static int approach(int value, int target, int step)
{
    if (value < target)
        return value + step < target ? value + step : target;
    return value - step > target ? value - step : target;
}

void drive_move(body_t *body, int vx, int vy, int spin, int accel, int spin_accel)
{
    body->vx = approach(body->vx, vx, accel);
    body->vy = approach(body->vy, vy, accel);
    body->spin = approach(body->spin, spin, spin_accel);
    body->x += body->vx;
    body->y += body->vy;
    body->heading += body->spin;
}

box_t drive_box(const body_t *body, int hx, int hy)
{
    return (box_t){ body->x >> 8, body->y >> 8, hx, hy, trig_cos(body->heading), trig_sin(body->heading) };
}

int box_extent_x(const box_t *box)
{
    return (box->hx * abs(box->c) + box->hy * abs(box->s)) >> 8;
}

int box_extent_y(const box_t *box)
{
    return (box->hx * abs(box->s) + box->hy * abs(box->c)) >> 8;
}

static bool collide_solid(body_t *body, const box_t *box, const box_t *solid)
{
    contact_t hit;
    if (!boxes_collide(box, solid, &hit))
        return false;

    body->x += hit.nx * hit.depth;
    body->y += hit.ny * hit.depth;
    /* Speeds are halved first: at full speed the products would nearly fill a 24-bit int. */
    int closing = (body->vx / 2 * hit.nx + body->vy / 2 * hit.ny) >> 8;
    if (closing < 0) {
        body->vx -= (hit.nx * closing) >> 7;
        body->vy -= (hit.ny * closing) >> 7;
    }
    return true;
}

/* Keeps one axis inside the field walls. Returns true if it had to move. */
static bool clamp_axis(int *position, int *velocity, int extent, int size)
{
    int low = extent << 8, high = (size - extent) << 8;
    if (*position < low) {
        *position = low;
        if (*velocity < 0)
            *velocity = 0;
        return true;
    }
    if (*position > high) {
        *position = high;
        if (*velocity > 0)
            *velocity = 0;
        return true;
    }
    return false;
}

void drive_collide(body_t *body, box_t *box, const box_t *solids, uint8_t count)
{
    /* The heading does not change here, so all of this is worked out once and only the centre is updated. */
    const int reach = box_reach(box), extent_x = box_extent_x(box), extent_y = box_extent_y(box);
    bool hit = true;

    /* A second pass settles a robot squeezed between a structure and a wall. */
    for (uint8_t pass = 0; pass < 2 && hit; pass++) {
        hit = false;
        for (const box_t *solid = solids; solid < solids + count; solid++) {
            const int hx = solid->s ? box_reach(solid) : solid->hx, hy = solid->s ? hx : solid->hy; /* turned solids reach further */
            if (abs(box->x - solid->x) >= reach + hx || abs(box->y - solid->y) >= reach + hy)
                continue;
            if (collide_solid(body, box, solid)) {
                hit = true;
                box->x = body->x >> 8;
                box->y = body->y >> 8;
            }
        }
        hit |= clamp_axis(&body->x, &body->vx, extent_x, FIELD_LENGTH);
        hit |= clamp_axis(&body->y, &body->vy, extent_y, FIELD_WIDTH);
        box->x = body->x >> 8;
        box->y = body->y >> 8;
    }
}
