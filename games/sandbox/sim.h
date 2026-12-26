#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stdint.h>

#include "drive.h"
#include "field.h"
#include "loose.h"
#include "match.h"
#include "robots.h"

/* No calculator headers and no drawing. */

typedef enum { KIND_BALL, KIND_RING, KIND_GOAL, KIND_COUNT } kind_t;
extern const piece_kind_t piece_kinds[KIND_COUNT];

#define PIECES 26
#define GOALS  2 /* the first pieces */
#define MAX_BALLS 3

typedef struct {
    const robot_spec_t *spec;
    body_t body;
    alliance_t alliance;
    uint8_t balls;  /* held */
    uint8_t wait;   /* steps to the next throw */
    piece_t *goal;  /* clamped behind it, or NULL */
    bool climbed;
} robot_t;

typedef struct {
    robot_t robot;
    match_t match;
    box_t solids[FIELD_SOLIDS];
    piece_t piece[PIECES];
} sim_t;

loose_t sim_loose(const sim_t *sim);

/* Lays out the field and puts the robot at its start. */
void sim_reset(sim_t *sim, alliance_t alliance, const robot_spec_t *spec);

/* Starts the match from the starting layout. */
void sim_start(sim_t *sim);

/* Advances one step. Returns true if there is something new to draw. */
bool sim_step(sim_t *sim, const drive_t *drive);

/* Runs only the match clock for one step, to keep real time when drawing is slow. */
void sim_skip(sim_t *sim);

/* The special key (X,T,0,n): climbs at the post, and anywhere else clamps or lets go of a goal. */
bool sim_special(sim_t *sim);

/* True before the match starts and after it ends. */
#define sim_waiting(sim) ((sim)->match.phase == MATCH_READY || (sim)->match.phase == MATCH_DONE)
#define sim_finished(sim) ((sim)->match.phase == MATCH_DONE)

/* True while the robot is drawn gold instead of green. */
#define robot_gold(robot) ((robot)->climbed)

#endif
