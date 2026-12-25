#ifndef MATCH_H
#define MATCH_H

#include <stdbool.h>
#include <stdint.h>

#include "units.h"

/* Match clock, amplification and score. Manual sections 6.4 and 6.5. No calculator headers. */

#define MATCH_STEPS_PER_SECOND 16

typedef enum {
    MATCH_READY, /* waiting for the player to start */
    MATCH_AUTO,
    MATCH_PAUSE,  /* 3 s between periods; notes still count for AUTO */
    MATCH_TELEOP,
    MATCH_SETTLE, /* 5 s of scoring after the buzzer */
    MATCH_DONE,
} match_phase_t;

typedef struct {
    uint8_t phase;         /* match_phase_t */
    uint16_t steps_left;   /* in this phase */
    uint16_t score[2];     /* by alliance_t */
    uint8_t banked;        /* amp notes saved towards amplification, at most 2 */
    uint8_t amplified;     /* steps left of it */
    uint8_t amplified_notes; /* that can still score 5 */
    bool left;             /* the LEAVE points were given */
} match_t;

void match_start(match_t *match);

/* Advances the clock one step. */
void match_step(match_t *match);

/* True while the player controls the robot: AUTO and TELEOP, not the pauses after them. */
bool match_enabled(const match_t *match);

/* Seconds on the arena timer. */
uint8_t match_seconds(const match_t *match);

void match_add_speaker(match_t *match, alliance_t alliance);
void match_add_amp(match_t *match, alliance_t alliance);

/* The robot cleared its starting zone. Counts once, in AUTO. */
void match_leave(match_t *match, alliance_t alliance);

/* The human player's amplify button. Returns true if it did something. */
bool match_amplify(match_t *match);

#endif
