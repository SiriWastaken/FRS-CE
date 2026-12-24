#ifndef DRIVE_H
#define DRIVE_H

#include <stdint.h>

#include "collide.h"
#include "trig.h"

/* A swerve robot as a moving rectangle: it speeds up, turns, and is stopped by structures and the field walls.
   Knows nothing about the game. Positions are field units times 256, speeds are the same per step. */

typedef struct {
    int x, y;
    int vx, vy;
    angle_t heading;
    int spin; /* angle per step */
} body_t;

/* Moves one step, changing the speeds by at most `accel` and `spin_accel`. */
void drive_move(body_t *body, int vx, int vy, int spin, int accel, int spin_accel);

/* The body as a rectangle with these half sizes, in field units. */
box_t drive_box(const body_t *body, int hx, int hy);

/* How far a turned box reaches along each field axis. */
int box_extent_x(const box_t *box);
int box_extent_y(const box_t *box);

/* Pushes the body, and `box` around it, out of the solids and back inside the field. */
void drive_collide(body_t *body, box_t *box, const box_t *solids, uint8_t count);

#endif
