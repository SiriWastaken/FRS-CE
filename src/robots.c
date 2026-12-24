#include "robots.h"

/* Speed to moving_hits are the figures FRS shows. FRS gives no size or height, so those are made up for every robot:
   different shapes within the frame perimeter limit (R104), and too tall for the trench from 90 fuel up.
   Where FRS's aiming was not known, robots that hit at least 70% on the move get a turret. */
const robot_spec_t robots[ROBOT_COUNT] = {
    { "2910", "Jack in the Bot", "Re-Blitz",
      .speed = 167, .accel = 29, .push = 130, .fire_rate = 32, .intake_rate = 50, .capacity = 55, .moving_hits = 0,
      .pass_range = 33, .turret = false, .length = 30, .width = 37, .tall = false, .guesses = 0 },
    { "4414", "HighTide", "RIPCURRENT",
      .speed = 141, .accel = 26, .push = 142, .fire_rate = 14, .intake_rate = 50, .capacity = 115, .moving_hits = 90,
      .pass_range = 31, .turret = true, .length = 35, .width = 34, .tall = true, .guesses = 0 },
};
