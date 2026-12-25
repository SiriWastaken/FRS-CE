#include "match.h"

static const uint8_t phase_seconds[] = {
    [MATCH_READY] = 0, [MATCH_AUTO] = 15, [MATCH_PAUSE] = 3, [MATCH_TELEOP] = 135, [MATCH_SETTLE] = 5, [MATCH_DONE] = 0,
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

void match_step(match_t *match)
{
    if (match->phase == MATCH_READY || match->phase == MATCH_DONE)
        return;
    if (match->amplified)
        match->amplified--;
    if (!--match->steps_left)
        enter(match, match->phase + 1);
}

bool match_enabled(const match_t *match)
{
    return match->phase == MATCH_AUTO || match->phase == MATCH_TELEOP;
}

uint8_t match_seconds(const match_t *match)
{
    if (match->phase == MATCH_READY)
        return phase_seconds[MATCH_AUTO];
    if (!match_enabled(match))
        return 0;
    return (match->steps_left + MATCH_STEPS_PER_SECOND - 1) / MATCH_STEPS_PER_SECOND;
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
    match->amplified = 10 * MATCH_STEPS_PER_SECOND;
    match->amplified_notes = 4;
    return true;
}
