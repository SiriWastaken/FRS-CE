#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stdint.h>

#include "drive.h"
#include "field.h"
#include "match.h"
#include "robots.h"

/* One step of the game. No calculator headers and no drawing.
   The shared code uses everything declared here except `solids`. */

#define SIM_STEPS_PER_SECOND MATCH_STEPS_PER_SECOND

typedef struct {
    const robot_spec_t *spec;
    body_t body;
    alliance_t alliance;
} robot_t;

typedef struct {
    robot_t robot;
    match_t match;
    box_t solids[FIELD_SOLIDS];
} sim_t;

/* Lays out the field and puts the robot at its start. */
void sim_reset(sim_t *sim, alliance_t alliance, const robot_spec_t *spec);

/* Starts the match from the starting layout. */
void sim_start(sim_t *sim);

/* Advances one step. Returns true if there is something new to draw. */
bool sim_step(sim_t *sim, const drive_t *drive);

/* Runs only the match clock for one step, to keep real time when drawing is slow. */
void sim_skip(sim_t *sim);

/* The special key (X,T,0,n). Returns true if it did something. */
bool sim_special(sim_t *sim);

/* True before the match starts and after it ends. */
#define sim_waiting(sim) ((sim)->match.phase == MATCH_READY || (sim)->match.phase == MATCH_DONE)
#define sim_finished(sim) ((sim)->match.phase == MATCH_DONE)

/* True while the robot is drawn gold instead of green. */
#define robot_gold(robot) ((void)(robot), false)

#endif
