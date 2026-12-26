#ifndef SAVE_SCORES_H
#define SAVE_SCORES_H

#include "scores.h"

/* Best scores live in an archived AppVar, one per game, so they survive a RAM reset. */

/* Fills the table in the order of `robots`. Robots without a saved score get 0. */
void scores_load(score_entry_t scores[], uint8_t count);
void scores_save(const score_entry_t scores[], uint8_t count);

#endif
