#ifndef NOTES_H
#define NOTES_H

#include "field.h"
#include "loose.h"

/* All NOTES that are not inside a robot or a source. No calculator headers. */

#define NOTES_STAGED 11
#define NOTES_SOURCE 45 /* at each source */
#define NOTES_MAX (NOTES_STAGED + 1 + NOTES_SOURCE) /* all of them, with the robot's first one, can lie on the field */
#define NOTE_RADIUS FIELD_UNITS(7)

typedef struct {
    piece_t note[NOTES_MAX];
    uint16_t seed;
} notes_t;

extern const piece_kind_t note_kinds[1];

/* Lays out the 3 notes in each wing and the 5 on the centre line. */
void notes_reset(notes_t *notes);

loose_t notes_loose(notes_t *notes);

#endif
