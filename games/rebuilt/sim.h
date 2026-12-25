#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stdint.h>

#include "drive.h"
#include "field.h"
#include "fuel.h"
#include "match.h"
#include "robots.h"

/* The robot's abilities, and the rules that tie it to the fuel and the match. No calculator headers and no drawing. */

#define SIM_STEPS_PER_SECOND MATCH_STEPS_PER_SECOND
#define SIM_SOLIDS (FUEL_SOLIDS + 4) /* the trench arms come last: only tall robots hit them */

typedef struct {
    const robot_spec_t *spec;
    body_t body;
    alliance_t alliance;
    uint8_t fuel;     /* held */
    bool raised;      /* the hopper is up: more room, but too tall for the trench */
    uint8_t shot_wait;   /* counts down to the next shot, in 1/SIM_STEPS_PER_SECOND of a fuel */
    uint8_t intake_room; /* fuel it can take in now, in the same unit */
} robot_t;

typedef struct {
    robot_t robot;
    box_t solids[SIM_SOLIDS];
    uint8_t chute[2]; /* fuel in each outpost */
    uint8_t tick;
    match_t match;
    fuel_t fuel;
} sim_t;

/* Lays out the field and puts the robot at its start. */
void sim_reset(sim_t *sim, alliance_t alliance, const robot_spec_t *spec);

/* Starts the match from the starting layout. */
void sim_start(sim_t *sim);

/* Advances one step. Returns true if there is something new to draw. */
bool sim_step(sim_t *sim, const drive_t *drive);

/* Fuel the robot can hold with its hopper as it is now. */
uint8_t sim_capacity(const robot_t *robot);

typedef enum { HOPPER_NONE, HOPPER_FREE, HOPPER_TOO_FULL, HOPPER_UNDER_TRENCH } hopper_t;

/* Whether the hopper can move now, and if not, why. */
hopper_t sim_hopper(const sim_t *sim);

/* Raises or lowers the hopper. Returns true if it moved. */
bool sim_toggle_hopper(sim_t *sim);

/* The special key (X,T,0,n): the same. Every game has one of these. */
#define sim_special sim_toggle_hopper

/* True before the match starts and after it ends. */
#define sim_waiting(sim) ((sim)->match.phase == MATCH_READY || (sim)->match.phase == MATCH_DONE)
#define sim_finished(sim) ((sim)->match.phase == MATCH_DONE)

/* True while the robot is drawn gold instead of green. */
#define robot_gold(robot) ((robot)->raised)

/* Runs only the match clock for one step, to keep real time when drawing is slow. */
void sim_skip(sim_t *sim);

#endif
