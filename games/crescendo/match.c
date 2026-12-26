#include "match.h"

#include "periods.h"

static const period_t periods[] = {
    [MATCH_READY] = { 0 }, [MATCH_AUTO] = { 15, .enabled = true }, [MATCH_PAUSE] = { .seconds = 3 },
    [MATCH_TELEOP] = { 135, .enabled = true }, [MATCH_SETTLE] = { .seconds = 5 }, [MATCH_DONE] = { 0 },
};

void match_start(match_t *match)
{
    *match = (match_t){ 0 };
    period_enter(periods, MATCH_AUTO, &match->phase, &match->steps_left);
}

void match_step(match_t *match)
{
    if (match->amplified)
        match->amplified--;
    period_step(periods, &match->phase, &match->steps_left);
}

bool match_enabled(const match_t *match)
{
    return periods[match->phase].enabled;
}

uint8_t match_seconds(const match_t *match)
{
    return period_seconds(periods, match->phase, match->steps_left);
}

static bool counts_for_auto(const match_t *match)
{
    return match->phase == MATCH_AUTO || match->phase == MATCH_PAUSE;
}

void match_add_speaker(match_t *match, alliance_t alliance)
{
    if (match->phase == MATCH_READY || match->phase == MATCH_DONE)
        return;
    if (match->amplified) {
        match->score[alliance] += 5;
        if (!--match->amplified_notes)
            match->amplified = 0;
    } else {
        match->score[alliance] += counts_for_auto(match) ? 5 : 2;
    }
}

void match_add_amp(match_t *match, alliance_t alliance)
{
    if (match->phase == MATCH_READY || match->phase == MATCH_DONE)
        return;
    match->score[alliance] += counts_for_auto(match) ? 2 : 1;
    if (match->banked < 2 && !match->amplified)
        match->banked++;
}

void match_leave(match_t *match, alliance_t alliance)
{
    if (match->phase != MATCH_AUTO || match->left)
        return;
    match->left = true;
    match->score[alliance] += 2;
}

bool match_amplify(match_t *match)
{
    if (match->phase != MATCH_TELEOP || match->banked < 2 || match->amplified)
        return false;
    match->banked = 0;
    match->amplified = 10 * SIM_STEPS_PER_SECOND;
    match->amplified_notes = 4;
    return true;
}
