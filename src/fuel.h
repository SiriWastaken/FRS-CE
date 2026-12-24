#ifndef FUEL_H
#define FUEL_H

#include <stdbool.h>
#include <stdint.h>

#include "collide.h"
#include "field.h"

/* All FUEL that is not inside a robot or a chute. No calculator headers.
   ponytail: fuel does not collide with other fuel, so pushed fuel can stack up. Real piles need fuel to collide. */

#define FUEL_TOTAL 504 /* manual 6.3.4 */
#define FUEL_MAX_MOVING 96
/* Resting fuel is also filed in 64 in square cells, so that only fuel near a robot or in view is looked at. */
#define FUEL_COLUMNS 11
#define FUEL_ROWS 5
#define FUEL_COLUMN(x) ((uint8_t)((uint16_t)(x) >> 9))
#define FUEL_NONE 0xFFFF
#define FUEL_SOLIDS 8 /* 2 hubs, 4 trench bases, 2 towers */

typedef struct {
    int16_t x, y; /* field units */
} fuel_ground_t;

typedef struct {
    int x, y, vx, vy; /* as in robot_t */
    uint8_t flight;   /* steps until it lands; 0 = rolling */
} fuel_moving_t;

typedef struct {
    fuel_ground_t ground[FUEL_TOTAL];
    fuel_moving_t moving[FUEL_MAX_MOVING];
    uint16_t ground_count;
    uint16_t cells[FUEL_ROWS][FUEL_COLUMNS]; /* first fuel in each cell, or FUEL_NONE */
    uint16_t next[FUEL_TOTAL];                 /* next fuel in the same cell */
    uint8_t moving_count;
    uint16_t hub_queue[2]; /* scored, waiting to come out of the hub */
    uint8_t hub_timer;
    uint16_t seed;
} fuel_t;

/* Removes the resting fuel. */
void fuel_clear(fuel_t *fuel);

/* Lays out the neutral zone, less the 8 preloaded in the robot, and the depots. */
void fuel_reset(fuel_t *fuel);

/* Pseudo-random number in [0, limit). */
int fuel_random(fuel_t *fuel, int limit);

/* Launches one fuel. Returns false if too many are already moving. */
bool fuel_launch(fuel_t *fuel, int x, int y, int vx, int vy, uint8_t flight);

/* Takes up to `room` fuel touching the robot's front and pushes the rest aside. Returns the number taken.
   Resting fuel only needs checking when the robot has moved. */
uint8_t fuel_sweep(fuel_t *fuel, const box_t *robot, uint8_t room, bool moved, const box_t *solids);

/* Moves fuel one step and adds what entered each hub to scored[]. */
void fuel_step(fuel_t *fuel, const box_t *solids, uint8_t scored[2]);

#endif
