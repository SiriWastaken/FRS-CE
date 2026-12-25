#include "match.h"

static const uint8_t phase_seconds[] = { [MATCH_READY] = 0, [MATCH_AUTO] = 15, [MATCH_TELEOP] = 135, [MATCH_DONE] = 0 };

static void enter(match_t *match, match_phase_t phase)
{
    match->phase = phase;
    match->steps_left = phase_seconds[phase] * MATCH_STEPS_PER_SECOND;
}

void match_start(match_t *match)
{
    *match = (match_t){ 0 };
    enter(match, MATCH_AUTO);
}

void match_step(match_t *match)
{
    if (match->phase != MATCH_READY && match->phase != MATCH_DONE && !--match->steps_left)
        enter(match, match->phase + 1);
}

uint8_t match_seconds(const match_t *match)
{
    if (match->phase == MATCH_READY)
        return phase_seconds[MATCH_AUTO];
    return (match->steps_left + MATCH_STEPS_PER_SECOND - 1) / MATCH_STEPS_PER_SECOND;
}
