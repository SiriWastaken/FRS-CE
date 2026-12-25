#include "robots.h"

const robot_spec_t robots[ROBOT_COUNT] = {
    { "ONE", "First robot", "Example, not a real team", .length = 34, .width = 34, .speed = 145, .accel = 28 },
    { "TWO", "Second robot", "Example, not a real team", .turrets = 1, .turret_x = -5, .length = 32, .width = 36,
      .shape = SHAPE_CHAMFERED, .speed = 125, .accel = 24 },
};
