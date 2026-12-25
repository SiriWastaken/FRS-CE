#include "robots.h"

#define EXAMPLE "Example, not a real team"

/* Made up to play differently from each other. To add a real robot, add a line with its team number and figures. */
const robot_spec_t robots[ROBOT_COUNT] = {
    { "EVEN", "All-rounder", EXAMPLE,
      .speed = 145, .accel = 28, .range = 12, .ready = 4, .moving_hits = 50, .turrets = 0, .length = 34, .width = 34 },
    { "FAST", "Quick, short range", EXAMPLE,
      .speed = 165, .accel = 32, .range = 8, .ready = 3, .moving_hits = 30, .turrets = 0, .length = 32, .width = 32 },
    { "LONG", "Slow, long range", EXAMPLE,
      .speed = 125, .accel = 24, .range = 18, .ready = 6, .moving_hits = 40, .turrets = 0, .length = 36, .width = 36,
      .shape = SHAPE_CHAMFERED },
    { "TURN", "Turret, scores on the move", EXAMPLE,
      .speed = 140, .accel = 26, .range = 13, .ready = 7, .moving_hits = 90, .turrets = 1, .turret_x = -5, .length = 34,
      .width = 36 },
};
