#include "periods.h"

#include "units.h"

void period_enter(const period_t *periods, uint8_t period, uint8_t *phase, uint16_t *steps_left)
{
    *phase = period;
    *steps_left = periods[period].seconds * SIM_STEPS_PER_SECOND;
}

bool period_step(const period_t *periods, uint8_t *phase, uint16_t *steps_left)
{
    if (!periods[*phase].seconds || --*steps_left)
        return false;
    period_enter(periods, *phase + 1, phase, steps_left);
    return true;
}

uint8_t period_seconds(const period_t *periods, uint8_t phase, uint16_t steps_left)
{
    if (!phase) /* before the match it shows what is coming */
        period_enter(periods, 1, &phase, &steps_left);
    if (!periods[phase].enabled)
        return 0;
    uint8_t seconds = (steps_left + SIM_STEPS_PER_SECOND - 1) / SIM_STEPS_PER_SECOND;
    while (periods[phase].runs_on)
        seconds += periods[++phase].seconds;
    return seconds;
}
