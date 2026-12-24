#include "robots.h"

/* Speed to moving_hits are the figures FRS shows. FRS gives no size or height, so those are made up for every robot:
   different shapes within the frame perimeter limit (R104), and too tall for the trench from 90 fuel up.
   Where FRS's aiming was not known, robots that hit at least 70% on the move get a turret. */
const robot_spec_t robots[ROBOT_COUNT] = {
    { "2910", "Jack in the Bot", "Re-Blitz",
      .speed = 167, .accel = 29, .push = 130, .fire_rate = 32, .intake_rate = 50, .capacity = 55, .moving_hits = 0,
      .pass_range = 33, .turret = false, .length = 30, .width = 37, .tall = false, .guesses = 0 },
    { "7558", "ALT-F4", "Vanguard",
      .speed = 148, .accel = 28, .push = 132, .fire_rate = 22, .intake_rate = 40, .capacity = 65, .moving_hits = 20,
      .pass_range = 30, .turret = false, .length = 33, .width = 35, .tall = false, .guesses = GUESS_PASS },
    { "1690", "Orbit", "KEPLER",
      .speed = 144, .accel = 29, .push = 130, .fire_rate = 13, .intake_rate = 40, .capacity = 50, .moving_hits = 95,
      .pass_range = 30, .turret = true, .length = 31, .width = 31, .tall = false, .guesses = GUESS_PASS },
    { "4414", "HighTide", "RIPCURRENT",
      .speed = 141, .accel = 26, .push = 142, .fire_rate = 14, .intake_rate = 50, .capacity = 115, .moving_hits = 90,
      .pass_range = 31, .turret = true, .length = 35, .width = 34, .tall = true, .guesses = 0 },
    { "1114", "Simbotics", "Simbot Tim",
      .speed = 132, .accel = 26, .push = 142, .fire_rate = 20, .intake_rate = 40, .capacity = 90, .moving_hits = 32,
      .pass_range = 30, .turret = false, .length = 38, .width = 31, .tall = true, .guesses = GUESS_AIM | GUESS_PASS },
    { "7769", "The CREW", "CHUNK",
      .speed = 144, .accel = 29, .push = 130, .fire_rate = 16, .intake_rate = 40, .capacity = 75, .moving_hits = 20,
      .pass_range = 30, .turret = false, .length = 32, .width = 37, .tall = false, .guesses = GUESS_AIM | GUESS_PASS },
    { "4946", "The Alpha Dogs", "MOTO MOTO",
      .speed = 144, .accel = 29, .push = 130, .fire_rate = 15, .intake_rate = 30, .capacity = 100, .moving_hits = 46,
      .pass_range = 30, .turret = false, .length = 36, .width = 33, .tall = true, .guesses = GUESS_AIM | GUESS_PASS },
    { "1678", "Citrus Circuits", "Limestone",
      .speed = 144, .accel = 29, .push = 130, .fire_rate = 24, .intake_rate = 35, .capacity = 85, .moving_hits = 6,
      .pass_range = 30, .turret = false, .length = 37, .width = 30, .tall = false, .guesses = GUESS_AIM | GUESS_PASS },
    { "254", "The Cheesy Poofs", "Overload",
      .speed = 144, .accel = 29, .push = 130, .fire_rate = 26, .intake_rate = 40, .capacity = 80, .moving_hits = 7,
      .pass_range = 30, .turret = false, .length = 34, .width = 33, .tall = false, .guesses = GUESS_AIM | GUESS_PASS },
    { "118", "Robonauts", "Artemis",
      .speed = 144, .accel = 29, .push = 130, .fire_rate = 11, .intake_rate = 24, .capacity = 50, .moving_hits = 75,
      .pass_range = 30, .turret = true, .length = 32, .width = 30, .tall = false, .guesses = GUESS_AIM | GUESS_PASS },
};
