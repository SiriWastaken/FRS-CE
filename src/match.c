#include "match.h"

#define GRACE_STEPS (3 * MATCH_STEPS_PER_SECOND) /* fuel still counts this long after a hub turns off */

static const uint8_t phase_seconds[] = {
    [MATCH_READY] = 0,    [MATCH_AUTO] = 20,    [MATCH_PAUSE] = 3,    [MATCH_TRANSITION] = 10,
    [MATCH_SHIFT_1] = 25, [MATCH_SHIFT_2] = 25, [MATCH_SHIFT_3] = 25, [MATCH_SHIFT_4] = 25,
    [MATCH_END_GAME] = 30, [MATCH_SETTLE] = 3,  [MATCH_DONE] = 0,
};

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

void match_step(match_t *match, uint8_t coin)
{
    if (match->phase == MATCH_READY || match->phase == MATCH_DONE || --match->steps_left)
        return;
    if (match->phase == MATCH_PAUSE) {
        /* The alliance that scored more in AUTO loses its hub first. */
        uint16_t blue = match->score[ALLIANCE_BLUE], red = match->score[ALLIANCE_RED];
        match->first_inactive = blue == red ? coin : blue > red ? ALLIANCE_BLUE : ALLIANCE_RED;
    }
    enter(match, match->phase + 1);
}

static bool in_teleop(const match_t *match)
{
    return match->phase >= MATCH_TRANSITION && match->phase <= MATCH_END_GAME;
}

bool match_enabled(const match_t *match)
{
    return match->phase == MATCH_AUTO || in_teleop(match);
}

uint8_t match_seconds(const match_t *match)
{
    if (match->phase == MATCH_READY)
        return phase_seconds[MATCH_AUTO];
    if (!match_enabled(match))
        return 0;
    uint8_t seconds = (match->steps_left + MATCH_STEPS_PER_SECOND - 1) / MATCH_STEPS_PER_SECOND;
    if (match->phase != MATCH_AUTO)
        for (uint8_t phase = match->phase + 1; phase <= MATCH_END_GAME; phase++)
            seconds += phase_seconds[phase];
    return seconds;
}

bool match_hub_active(const match_t *match, alliance_t alliance)
{
    if (match->phase == MATCH_READY || match->phase == MATCH_DONE)
        return false;
    if (match->phase < MATCH_SHIFT_1 || match->phase > MATCH_SHIFT_4)
        return true;
    bool odd_shift = (match->phase - MATCH_SHIFT_1) % 2 == 0;
    return (alliance == match->first_inactive) != odd_shift;
}

void match_add_fuel(match_t *match, alliance_t alliance)
{
    /* A hub that is off was always on in the phase before. */
    bool grace = match->phase >= MATCH_SHIFT_1 && match->phase <= MATCH_SHIFT_4 &&
                 match->steps_left > phase_seconds[match->phase] * MATCH_STEPS_PER_SECOND - GRACE_STEPS;
    if (grace || match_hub_active(match, alliance))
        match->score[alliance]++;
}
