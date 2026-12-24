#include "timing.h"

#include <time.h>

#define ZOOMS 3

static clock_t last;
static uint32_t current[TIME_PARTS], total[ZOOMS][TIME_PARTS];
static unsigned frames[ZOOMS];

void timing_begin(void)
{
    for (uint8_t i = 0; i < TIME_PARTS; i++)
        current[i] = 0;
    last = clock();
}

void timing_mark(time_part_t part)
{
    const clock_t now = clock();
    current[part] += now - last;
    last = now;
}

void timing_end(uint8_t zoom)
{
    for (uint8_t i = 0; i < TIME_PARTS; i++)
        total[zoom][i] += current[i];
    frames[zoom]++;
}

unsigned timing_frames(uint8_t zoom)
{
    return frames[zoom];
}

unsigned timing_part(uint8_t zoom, time_part_t part)
{
    if (!frames[zoom])
        return 0;
    /* The average first: a long session times 10,000 would not fit in 32 bits. */
    return total[zoom][part] * 16 / frames[zoom] * 625 / CLOCKS_PER_SEC;
}
