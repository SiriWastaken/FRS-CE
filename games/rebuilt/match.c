#include "match.h"

#include "periods.h"

#define GRACE_STEPS (3 * SIM_STEPS_PER_SECOND) /* fuel still counts this long after a hub turns off */

static const period_t periods[] = {
    [MATCH_READY] = { 0 },
    [MATCH_AUTO] = { 20, .enabled = true },
    [MATCH_PAUSE] = { .seconds = 3 },
    [MATCH_TRANSITION] = { 10, .enabled = true, .runs_on = true },
    [MATCH_SHIFT_1] = { 25, .enabled = true, .runs_on = true },
    [MATCH_SHIFT_2] = { 25, .enabled = true, .runs_on = true },
    [MATCH_SHIFT_3] = { 25, .enabled = true, .runs_on = true },
    [MATCH_SHIFT_4] = { 25, .enabled = true, .runs_on = true },
    [MATCH_END_GAME] = { 30, .enabled = true },
    [MATCH_SETTLE] = { .seconds = 3 },
    [MATCH_DONE] = { 0 },
};

void match_start(match_t *match)
{
    *match = (match_t){ 0 };
    period_enter(periods, MATCH_AUTO, &match->phase, &match->steps_left);
}

void match_step(match_t *match, uint8_t coin)
{
    if (period_step(periods, &match->phase, &match->steps_left) && match->phase == MATCH_TRANSITION) {
        /* The alliance that scored more in AUTO loses its hub first. */
        const uint16_t blue = match->score[ALLIANCE_BLUE], red = match->score[ALLIANCE_RED];
        match->first_inactive = blue == red ? coin : blue > red ? ALLIANCE_BLUE : ALLIANCE_RED;
    }
}

bool match_enabled(const match_t *match)
{
    return periods[match->phase].enabled;
}

uint8_t match_seconds(const match_t *match)
{
    return period_seconds(periods, match->phase, match->steps_left);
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
                 match->steps_left > periods[match->phase].seconds * SIM_STEPS_PER_SECOND - GRACE_STEPS;
    if (grace || match_hub_active(match, alliance))
        match->score[alliance]++;
}
