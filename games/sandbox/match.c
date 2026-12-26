#include "match.h"

#include "periods.h"

static const period_t periods[] = {
    [MATCH_READY] = { 0 },
    [MATCH_AUTO] = { 15, .enabled = true, .runs_on = true },
    [MATCH_DRIVER] = { 105, .enabled = true },
    [MATCH_DONE] = { 0 },
};

void match_start(match_t *match)
{
    *match = (match_t){ 0 };
    period_enter(periods, MATCH_AUTO, &match->phase, &match->steps_left);
}

void match_step(match_t *match)
{
    period_step(periods, &match->phase, &match->steps_left);
}

uint8_t match_seconds(const match_t *match)
{
    return period_seconds(periods, match->phase, match->steps_left);
}
