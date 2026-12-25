#include "robots.h"

#define EXAMPLE "Example, not a real team"

#define UNKNOWN (GUESS_ACCEL | GUESS_MOVING)

/* Speed, range, accuracy, delay and amp time are the team's figures on FRS. The rest: README.md. */
const robot_spec_t robots[ROBOT_COUNT] = {
    { "254", "The Cheesy Poofs", "Vortex",
      .speed = 177, .accel = 28, .range = 184, .delay = 20, .amp = 50, .accuracy = 97, .moving_hits = 97,
      .turrets = 1, .turret_x = -2, .length = 34, .width = 34, .guesses = UNKNOWN },
    { "1678", "Citrus Circuits", "Nik",
      .speed = 161, .accel = 28, .range = 207, .delay = 15, .amp = 50, .accuracy = 100, .moving_hits = 100,
      .length = 33, .width = 33, .guesses = UNKNOWN },
    { "7558", "ALT-F4", "Ventura",
      .speed = 148, .accel = 28, .range = 148, .delay = 35, .amp = 60, .accuracy = 90, .moving_hits = 90,
      .length = 34, .width = 34, .guesses = UNKNOWN | GUESS_AIM | GUESS_SIZE },
    { "5940", "BREAD", "Roti",
      .speed = 180, .accel = 28, .range = 197, .delay = 30, .amp = 60, .accuracy = 96, .moving_hits = 96,
      .length = 32, .width = 32, .guesses = UNKNOWN | GUESS_SIZE },

    /* Made up to play differently from each other. */
    { "EVEN", "All-rounder", EXAMPLE,
      .speed = 145, .accel = 28, .range = 120, .delay = 40, .amp = 50, .accuracy = 100, .moving_hits = 50,
      .length = 34, .width = 34 },
    { "FAST", "Quick, short range", EXAMPLE,
      .speed = 165, .accel = 32, .range = 80, .delay = 30, .amp = 50, .accuracy = 100, .moving_hits = 30,
      .length = 32, .width = 32 },
    { "LONG", "Slow, long range", EXAMPLE,
      .speed = 125, .accel = 24, .range = 180, .delay = 60, .amp = 50, .accuracy = 100, .moving_hits = 40,
      .length = 36, .width = 36, .shape = SHAPE_CHAMFERED },
    { "TURN", "Turret, scores on the move", EXAMPLE,
      .speed = 140, .accel = 26, .range = 130, .delay = 70, .amp = 50, .accuracy = 100, .moving_hits = 90,
      .turrets = 1, .turret_x = -5, .length = 34, .width = 36 },
};
