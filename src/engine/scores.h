#ifndef SCORES_H
#define SCORES_H

#include <stdbool.h>
#include <stdint.h>

/* The best score of each robot. No calculator headers. */

typedef struct {
    char team[8]; /* up to 7 letters. Text, not a pointer, because it is saved to a file */
    uint16_t best; /* 0 = none yet */
} score_entry_t;

/* The entry of this team, or NULL. */
score_entry_t *find_entry(score_entry_t scores[], uint8_t count, const char *team);

/* Raises the entry to this score. Returns true if it is a new record. */
bool scores_update(score_entry_t *entry, uint16_t score);

/* The entry with the highest score, or NULL if there are no scores yet. */
const score_entry_t *scores_top(const score_entry_t scores[], uint8_t count);

#endif
