#ifndef PERIODS_H
#define PERIODS_H

#include <stdbool.h>
#include <stdint.h>

/* The match clock. A game lists its periods in order. The first is the wait for the player and the last is the end:
   both have 0 seconds, and the clock does not leave them. No calculator headers. */

typedef struct {
    uint8_t seconds;
    bool enabled; /* the player controls the robot */
    bool runs_on; /* the arena timer goes on into the next period, instead of stopping at 0 */
} period_t;

void period_enter(const period_t *periods, uint8_t period, uint8_t *phase, uint16_t *steps_left);

/* Advances the clock one step. Returns true if a new period began. */
bool period_step(const period_t *periods, uint8_t *phase, uint16_t *steps_left);

/* Seconds on the arena timer. */
uint8_t period_seconds(const period_t *periods, uint8_t phase, uint16_t steps_left);

#endif
