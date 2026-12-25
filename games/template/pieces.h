#ifndef PIECES_H
#define PIECES_H

#include <stdint.h>

/* What the drawing code remembers about the game pieces in each of its two buffers. This game has no pieces. */

#define PIECES_MAX_MOVING 1 /* the most that can roll or fly at once, and at least 1 */

typedef struct {
    uint8_t unused; /* games/crescendo/pieces.h remembers the place of every note */
} pieces_shown_t;

#endif
