#include "scores.h"

#include <stddef.h>
#include <string.h>

score_entry_t *find_entry(score_entry_t scores[], uint8_t count, const char *team)
{
    for (uint8_t i = 0; i < count; i++)
        if (strcmp(scores[i].team, team) == 0)
            return &scores[i];
    return NULL;
}

bool scores_update(score_entry_t *entry, uint16_t score)
{
    if (score <= entry->best)
        return false;
    entry->best = score;
    return true;
}

const score_entry_t *scores_top(const score_entry_t scores[], uint8_t count)
{
    const score_entry_t *top = NULL;
    for (uint8_t i = 0; i < count; i++)
        if (scores[i].best > (top ? top->best : 0))
            top = &scores[i];
    return top;
}
