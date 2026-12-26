#ifndef DRIVE_H
#define DRIVE_H

#include <stdint.h>

#include "collide.h"
#include "trig.h"
#include "units.h"

/* A robot as a moving rectangle: it speeds up, turns, and is stopped by structures and the field walls.
   Knows nothing about the game. Positions are field units times 256, speeds are the same per step. */

/* ponytail: how much slower a drivetrain strafes, and how far one slides, are estimates. */
typedef enum {
    /* The arrows drive the way they point on the screen, whichever way the robot faces. */
    DRIVE_SWERVE,  /* the same speed every way. Also for X-drive */
    DRIVE_MECANUM, /* strafes at 3/4 speed */
    DRIVE_SLIDE,   /* H-drive: tank with a wheel for strafing, at half speed */
    /* Differential: up and down drive ahead and back, left and right turn. */
    DRIVE_TANK,    /* never moves sideways */
    DRIVE_OMNI,    /* tank on omni wheels: slides on when it turns */
} drivetrain_t;

#define drive_is_differential(drivetrain) ((drivetrain) >= DRIVE_TANK)

#define DRIVE_MAX_SPIN   (65536 / SIM_STEPS_PER_SECOND) /* one turn per second */
#define DRIVE_SPIN_ACCEL (DRIVE_MAX_SPIN * 4 / SIM_STEPS_PER_SECOND) /* full spin in a quarter of a second */

typedef struct {
    int x, y;
    int vx, vy;
    angle_t heading;
    int spin; /* angle per step */
} body_t;

/* Top speed and acceleration per step, from tenths of a ft/s and from ft/s2. */
int drive_speed(uint8_t tenths);
int drive_accel(uint8_t accel);

/* The turn the keys ask for: -1, 0 or 1. On a differential drive the arrows turn too. */
int drive_turn(const drive_t *keys, uint8_t drivetrain);

/* Moves the robot one step as its drivetrain can. The game gives the spin, so that it can aim: usually
   drive_turn() * DRIVE_MAX_SPIN. */
void drive_robot(body_t *body, uint8_t drivetrain, const drive_t *keys, int speed, int accel, int spin);

/* Moves one step, changing the speeds by at most `accel` and `spin_accel`. */
void drive_move(body_t *body, int vx, int vy, int spin, int accel, int spin_accel);

/* The body as a rectangle with these half sizes, in field units. */
box_t drive_box(const body_t *body, int hx, int hy);

/* The robot's outline, from its size in inches. */
box_t drive_outline(const body_t *body, uint8_t length, uint8_t width);

/* How far a turned box reaches along each field axis. */
int box_extent_x(const box_t *box);
int box_extent_y(const box_t *box);

/* Pushes the body, and `box` around it, out of the solids and back inside the field. */
void drive_collide(body_t *body, box_t *box, const box_t *solids, uint8_t count);

/* The same for one solid. Returns true if they touched. */
bool drive_collide_one(body_t *body, box_t *box, const box_t *solid);

/* drive_collide, unless the body has not moved since `old`: then it is already clear of everything.
   Returns true if it ended up somewhere else, so not when it is pressed against a wall. */
bool drive_settle(body_t *body, const body_t *old, box_t *box, const box_t *solids, uint8_t count);

/* True if any part of the box may be in the area. It is measured by its reach, so a turned corner can count early. */
bool box_in_area(const box_t *box, const field_rect_t *area);

#endif
