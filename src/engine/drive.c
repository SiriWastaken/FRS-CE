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

int drive_speed(uint8_t tenths)
{
    return tenths * (STEP_SPEED(12) / 2) / 5;
}

int drive_accel(uint8_t accel)
{
    return accel * STEP_SPEED(12) / SIM_STEPS_PER_SECOND;
}

int drive_turn(const drive_t *keys, uint8_t drivetrain)
{
    const int turn = drive_is_differential(drivetrain) ? keys->turn - keys->x : keys->turn;
    return (turn > 0) - (turn < 0);
}

/* Turns a speed by an angle. Halved first: at full speed the products would not fit in a 24-bit int. */
static void rotate(int *x, int *y, int c, int s)
{
    const int half_x = *x / 2, half_y = *y / 2;
    *x = (half_x * c - half_y * s) >> 7;
    *y = (half_x * s + half_y * c) >> 7;
}

static void differential(body_t *body, uint8_t drivetrain, int ahead, int accel, int spin)
{
    int along = body->vx, across = body->vy;

    if (spin) /* one side is at full speed already, so the other slows down */
        ahead = ahead / 4 * 3;
    body->spin = approach(body->spin, spin, DRIVE_SPIN_ACCEL);
    body->heading += body->spin;
    const int c = trig_cos(body->heading), s = trig_sin(body->heading);
    rotate(&along, &across, c, -s);
    along = approach(along, ahead, accel);
    across -= across * 2 / SIM_STEPS_PER_SECOND;
    if (drivetrain == DRIVE_TANK || abs(across) < 64)
        across = 0;
    rotate(&along, &across, c, s);
    body->vx = along;
    body->vy = across;
    body->x += body->vx;
    body->y += body->vy;
}

void drive_robot(body_t *body, uint8_t drivetrain, const drive_t *keys, int speed, int accel, int spin)
{
    if (drive_is_differential(drivetrain)) {
        differential(body, drivetrain, keys->y * speed, accel, spin);
        return;
    }
    if (keys->x && keys->y)
        speed = speed / 256 * 181; /* same speed on diagonals */
    int vx = keys->x * speed, vy = keys->y * speed;
    if (drivetrain != DRIVE_SWERVE) {
        const int c = trig_cos(body->heading), s = trig_sin(body->heading);
        rotate(&vx, &vy, c, -s);
        vy = drivetrain == DRIVE_MECANUM ? vy / 4 * 3 : vy / 2;
        rotate(&vx, &vy, c, s);
    }
    drive_move(body, vx, vy, spin, accel, DRIVE_SPIN_ACCEL);
}

box_t drive_box(const body_t *body, int hx, int hy)
{
    return (box_t){ body->x >> 8, body->y >> 8, hx, hy, trig_cos(body->heading), trig_sin(body->heading) };
}

box_t drive_outline(const body_t *body, uint8_t length, uint8_t width)
{
    return drive_box(body, length * FIELD_UNITS(0.5), width * FIELD_UNITS(0.5));
}

int box_extent_x(const box_t *box)
{
    return (box->hx * abs(box->c) + box->hy * abs(box->s)) >> 8;
}

int box_extent_y(const box_t *box)
{
    return (box->hx * abs(box->s) + box->hy * abs(box->c)) >> 8;
}

bool drive_collide_one(body_t *body, box_t *box, const box_t *solid)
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
    box->x = body->x >> 8;
    box->y = body->y >> 8;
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
            hit |= drive_collide_one(body, box, solid);
        }
        hit |= clamp_axis(&body->x, &body->vx, extent_x, FIELD_LENGTH);
        hit |= clamp_axis(&body->y, &body->vy, extent_y, FIELD_WIDTH);
        box->x = body->x >> 8;
        box->y = body->y >> 8;
    }
}

static bool moved(const body_t *now, const body_t *old)
{
    return now->x != old->x || now->y != old->y || now->heading != old->heading;
}

bool drive_settle(body_t *body, const body_t *old, box_t *box, const box_t *solids, uint8_t count)
{
    if (moved(body, old))
        drive_collide(body, box, solids, count);
    return moved(body, old);
}

bool box_in_area(const box_t *box, const field_rect_t *area)
{
    const int x = box_extent_x(box), y = box_extent_y(box);
    return box->x + x > area->x0 && box->x - x < area->x1 && box->y + y > area->y0 && box->y - y < area->y1;
}
