#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stdint.h>

#include "drive.h"
#include "field.h"
#include "match.h"
#include "notes.h"
#include "robots.h"

/* The robot's abilities, and the rules that tie it to the notes and the match. No calculator headers and no drawing. */

#define SIM_STEPS_PER_SECOND MATCH_STEPS_PER_SECOND

typedef struct {
    const robot_spec_t *spec;
    body_t body;
    alliance_t alliance;
    bool note;    /* holds one. The rules allow no more */
    uint8_t wait;   /* steps until it can take the next note from the source */
    uint8_t aiming; /* shot_t that Alpha is held for */
    uint8_t held;   /* steps since then, up to 255 */
} robot_t;

typedef struct {
    robot_t robot;
    box_t solids[FIELD_SOLIDS];
    uint8_t source; /* notes left at the player's source */
    match_t match;
    notes_t notes;
} sim_t;

/* Lays out the field and puts the robot at its start. */
void sim_reset(sim_t *sim, alliance_t alliance, const robot_spec_t *spec);

/* Starts the match from the starting layout. */
void sim_start(sim_t *sim);

/* Advances one step. Returns true if there is something new to draw. */
bool sim_step(sim_t *sim, const drive_t *drive);

/* Runs only the match clock for one step, to keep real time when drawing is slow. */
void sim_skip(sim_t *sim);

/* The special key (X,T,0,n): amplifies the speaker. Returns true if it did something. */
bool sim_special(sim_t *sim);

/* What Alpha does from here. */
typedef enum { SHOT_SPEAKER, SHOT_AMP, SHOT_PASS } shot_t;
shot_t sim_shot(const sim_t *sim);

/* True before the match starts and after it ends. */
#define sim_waiting(sim) ((sim)->match.phase == MATCH_READY || (sim)->match.phase == MATCH_DONE)
#define sim_finished(sim) ((sim)->match.phase == MATCH_DONE)

/* True while the robot is drawn gold instead of green. */
#define robot_gold(robot) ((robot)->note)

#endif
