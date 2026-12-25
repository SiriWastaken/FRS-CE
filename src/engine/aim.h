#ifndef AIM_H
#define AIM_H

#include <stdbool.h>

#include "trig.h"

/* Aiming at a point (dx, dy) field units away. No calculator headers. */

/* Within 7% of the real distance. */
int distance_to(int dx, int dy);

/* Turn rate that brings the robot's front round to the point without overshoot. *aimed is set once it is there. */
int aim_spin(angle_t heading, int dx, int dy, int max_spin, bool *aimed);

#endif
