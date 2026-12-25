#ifndef FUEL_H
#define FUEL_H

#include <stdbool.h>
#include <stdint.h>

#include "collide.h"
#include "field.h"

/* All FUEL that is not inside a robot or a chute. No calculator headers.
   Fuel at rest is only a number per tile, 12 in square: about what four fuel cover. Moving fuel is tracked one by one.
   ponytail: a tile holds any amount, so pushed fuel can stack up. Real piles need fuel to collide. */

#define FUEL_TOTAL 504 /* manual 6.3.4 */
#define FUEL_MAX_MOVING 96
#define FUEL_TILE 96 /* field units */
#define FUEL_COLUMNS 54
#define FUEL_ROWS 26
/* The tiles are centred on the field. No fuel can lie in the strip outside them: it is thinner than a fuel's radius. */
#define FUEL_X0 ((FIELD_LENGTH - FUEL_COLUMNS * FUEL_TILE) / 2)
#define FUEL_Y0 ((FIELD_WIDTH - FUEL_ROWS * FUEL_TILE) / 2)
#define FUEL_TILE_MAX 254
#define FUEL_BLOCKED 255 /* inside a structure */
#define FUEL_SOLIDS 8 /* 2 hubs, 4 trench bases, 2 towers */

typedef struct {
    int x, y, vx, vy; /* as in body_t */
    uint8_t flight;   /* steps until it lands; 0 = rolling */
} fuel_moving_t;

typedef struct {
    uint8_t tiles[FUEL_ROWS][FUEL_COLUMNS]; /* fuel at rest in each, or FUEL_BLOCKED */
    uint16_t version;                       /* changes whenever a tile does */
    fuel_moving_t moving[FUEL_MAX_MOVING];
    uint8_t moving_count;
    uint16_t hub_queue[2]; /* scored, waiting to come out of the hub */
    uint8_t hub_timer;
    uint16_t seed;
} fuel_t;

/* Field position of a tile's lower left corner. */
int fuel_tile_x(uint8_t column);
int fuel_tile_y(uint8_t row);

/* Removes the resting fuel. */
void fuel_clear(fuel_t *fuel);

/* Lays out the neutral zone, less the 8 preloaded in the robot, and the depots. */
void fuel_reset(fuel_t *fuel, const box_t *solids);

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
