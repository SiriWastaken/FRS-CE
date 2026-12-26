#ifndef PIECES_H
#define PIECES_H

#include "notes.h"

#define PIECES_MAX_MOVING NOTES_MAX

typedef struct {
    loose_shown_t note[NOTES_MAX];
} pieces_shown_t;

#endif
