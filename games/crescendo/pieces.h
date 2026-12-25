#ifndef PIECES_H
#define PIECES_H

#include "notes.h"

#define PIECES_MAX_MOVING NOTES_MAX

typedef struct {
    struct { bool resting; int16_t x, y; } note[NOTES_MAX]; /* field units */
} pieces_shown_t;

#endif
