#ifndef LOOSE_H
#define LOOSE_H

#include <stdbool.h>
#include <stdint.h>

#include "drive.h"

/* Game pieces that are tracked one by one: up to about 60. games/rebuilt/fuel.c is for hundreds of the same kind.
   They are taken in, pushed, carried, thrown, and counted where they lie. No calculator headers.
   ponytail: pieces do not collide with each other, so they can overlap. */

typedef enum {
    PIECE_NONE,
    PIECE_RESTING,
    PIECE_ROLLING,
    PIECE_CARRIED, /* moves with the robot. Drawn over it, like all that follow */
    PIECE_FLYING,
    PIECE_SCORING, /* flying, and gone when it lands */
} piece_state_t;

typedef struct {
    uint8_t state;  /* piece_state_t */
    uint8_t flight; /* steps until it lands */
    uint8_t kind;   /* index into the game's kinds */
    uint8_t load;   /* for the game: what is stacked on it, for example */
    int x, y, vx, vy; /* as in body_t */
} piece_t;

typedef struct {
    uint8_t radius; /* field units */
    uint8_t hit;    /* half size used against structures, field units */
    bool heavy;     /* not taken in or bounced off, but pushed: it stops the robot when it cannot move on */
} piece_kind_t;

typedef struct {
    piece_t *piece;
    uint8_t count;
    const piece_kind_t *kinds;
} loose_t;

/* What the drawing code remembers of a piece in each of its two buffers, for a game's pieces.h. */
typedef struct {
    bool resting;
    uint8_t kind;
    int16_t x, y; /* field units */
} loose_shown_t;

/* Launches a piece that lands (dx, dy) field units away. Returns false if there is no room for it. */
bool loose_launch(const loose_t *loose, uint8_t kind, int x, int y, int dx, int dy, int speed, bool scores);

/* Light pieces on the carpet that touch the robot: one at the front goes in if the robot wants its kind (bit 1 << kind),
   the others are pushed away. Returns the piece it took, whose state is now PIECE_NONE, or NULL. */
piece_t *loose_touch(const loose_t *loose, const box_t *robot, uint8_t wanted);

/* Heavy pieces are pushed ahead of the robot, or stop it. Returns true if any moved. */
bool loose_shove(const loose_t *loose, body_t *body, box_t *robot, const box_t *solids, uint8_t solid_count);

/* Moves the pieces one step. Adds those that scored to scored[kind]. */
void loose_step(const loose_t *loose, const box_t *solids, uint8_t solid_count, uint8_t *scored);

/* Holds a carried piece this far ahead of the robot's centre, or behind it, in field units. */
void loose_carry(piece_t *piece, const body_t *body, int ahead);

/* The heavy piece nearest to a point ahead of the robot's centre and within reach of it, or NULL. */
piece_t *loose_reach(const loose_t *loose, const body_t *body, int ahead, int reach);

/* Pieces of a kind on the carpet with their middle in the area. */
uint8_t loose_in_area(const loose_t *loose, uint8_t kind, const field_rect_t *area);

/* True if any roll or fly. */
bool loose_moving(const loose_t *loose);

#endif
