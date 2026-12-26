#ifndef RANDOM_H
#define RANDOM_H

#include <stdint.h>

/* Pseudo-random number in [0, limit). The game keeps the seed, so a match can be played again. */
int random_below(uint16_t *seed, int limit);

#endif
