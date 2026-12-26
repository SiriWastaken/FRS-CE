#ifndef PIECES_H
#define PIECES_H

#include "sim.h"

#define PIECES_MAX_MOVING PIECES

typedef struct {
    loose_shown_t piece[PIECES];
} pieces_shown_t;

#endif
