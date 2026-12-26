#ifndef MATCH_H
#define MATCH_H

#include <stdbool.h>
#include <stdint.h>

/* Match clock and score. No calculator headers. */

typedef enum { MATCH_READY, MATCH_AUTO, MATCH_DRIVER, MATCH_DONE } match_phase_t;

typedef struct {
    uint8_t phase;       /* match_phase_t */
    uint16_t steps_left; /* in this phase */
    uint16_t score[2];   /* by alliance_t */
} match_t;

void match_start(match_t *match);

/* Advances the clock one step. */
void match_step(match_t *match);

/* Seconds on the arena timer. It does not stop between the periods. */
uint8_t match_seconds(const match_t *match);

#endif
