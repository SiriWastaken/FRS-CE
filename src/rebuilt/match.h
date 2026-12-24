#ifndef MATCH_H
#define MATCH_H

#include <stdbool.h>
#include <stdint.h>

#include "field.h"

/* Match clock, hub status and score. Manual sections 6.4 and 6.5. No calculator headers. */

#define MATCH_STEPS_PER_SECOND 32

typedef enum {
    MATCH_READY, /* waiting for the player to start */
    MATCH_AUTO,
    MATCH_PAUSE, /* 3 s between periods; fuel still counts for AUTO */
    MATCH_TRANSITION,
    MATCH_SHIFT_1, MATCH_SHIFT_2, MATCH_SHIFT_3, MATCH_SHIFT_4,
    MATCH_END_GAME,
    MATCH_SETTLE, /* 3 s of scoring after the buzzer */
    MATCH_DONE,
} match_phase_t;

typedef struct {
    uint8_t phase;          /* match_phase_t */
    uint16_t steps_left;    /* in this phase */
    uint16_t score[2];      /* by alliance_t */
    uint8_t first_inactive; /* alliance whose hub is off in shifts 1 and 3 */
} match_t;

void match_start(match_t *match);

/* Advances the clock one step. The coin (0 or 1) breaks an AUTO tie. */
void match_step(match_t *match, uint8_t coin);

/* True while the player controls the robot: AUTO and TELEOP, not the pauses after them. */
bool match_enabled(const match_t *match);

/* Seconds on the arena timer. */
uint8_t match_seconds(const match_t *match);

bool match_hub_active(const match_t *match, alliance_t alliance);

/* One fuel went through this alliance's hub. */
void match_add_fuel(match_t *match, alliance_t alliance);

#endif
