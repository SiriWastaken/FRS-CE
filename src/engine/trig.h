#ifndef TRIG_H
#define TRIG_H

#include <stdint.h>

/* Angles are 16-bit: 65536 is a full turn, counter-clockwise from +x. Results are scaled by 256. */
typedef uint16_t angle_t;

int trig_sin(angle_t angle);
int trig_cos(angle_t angle);

#endif
