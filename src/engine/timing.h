#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>

/* Where the time of a frame goes, averaged for each zoom level. Shown on the timing screen. */

typedef enum { TIME_PHYSICS, TIME_WAIT, TIME_FIELD, TIME_PIECES, TIME_ROBOT, TIME_BARS, TIME_PARTS } time_part_t;

/* Starts a frame. Nothing counts until timing_end, so a loop without a frame leaves no trace. */
void timing_begin(void);

/* Adds the time since the last call to one part. */
void timing_mark(time_part_t part);

/* Counts the frame, at this zoom level. */
void timing_end(uint8_t zoom);

unsigned timing_frames(uint8_t zoom);

/* Tenths of a millisecond a frame. */
unsigned timing_part(uint8_t zoom, time_part_t part);

#endif
