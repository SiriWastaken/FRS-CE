#ifndef NOTES_H
#define NOTES_H

#include <stdbool.h>
#include <stdint.h>

#include "field.h"

/* All NOTES that are not inside a robot or a source. No calculator headers.
   ponytail: notes do not collide with each other, so they can overlap. */

#define NOTES_STAGED 11
#define NOTES_SOURCE 45 /* at each source */
#define NOTES_MAX (NOTES_STAGED + 1 + NOTES_SOURCE) /* all of them, with the robot's first one, can lie on the field */
#define NOTE_RADIUS FIELD_UNITS(7)

typedef enum { NOTE_NONE, NOTE_RESTING, NOTE_ROLLING, NOTE_FLYING, NOTE_SCORING /* flying into the speaker */ } note_state_t;

typedef struct {
    uint8_t state; /* note_state_t */
    uint8_t flight; /* steps until it lands */
    int x, y, vx, vy; /* as in body_t */
} note_t;

typedef struct {
    note_t note[NOTES_MAX];
    uint16_t seed;
} notes_t;

/* Lays out the 3 notes in each wing and the 5 on the centre line. */
void notes_reset(notes_t *notes);

/* Pseudo-random number in [0, limit). */
int notes_random(notes_t *notes, int limit);

/* Launches a note that lands (dx, dy) field units away. Returns false if there is no room for it. */
bool notes_launch(notes_t *notes, int x, int y, int dx, int dy, int speed, bool scores);

/* Notes on the carpet that touch the robot: one at the front goes in if there is room, the others are pushed away.
   Returns true if it took one. */
bool notes_touch(notes_t *notes, const box_t *robot, bool room);

/* Moves the notes one step. Returns the number that went into the speaker. */
uint8_t notes_step(notes_t *notes, const box_t *solids);

bool notes_moving(const notes_t *notes);

#endif
