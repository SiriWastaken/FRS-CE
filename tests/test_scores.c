#include <assert.h>
#include <stddef.h>
#include <stdio.h>

#include "scores.h"

int main(void)
{
    score_entry_t scores[] = { { "254", 0 }, { "1678", 0 }, { "99999V", 0 } };

    /* First, last, missing, and a name that only starts the same. */
    assert(find_entry(scores, 3, "254") == &scores[0]);
    assert(find_entry(scores, 3, "99999V") == &scores[2]);
    assert(find_entry(scores, 3, "610") == NULL);
    assert(find_entry(scores, 3, "25") == NULL);

    /* No scores yet, then only a higher score is a record. */
    assert(scores_top(scores, 3) == NULL);
    assert(!scores_update(&scores[1], 0));
    assert(scores_update(&scores[1], 390) && scores[1].best == 390);
    assert(!scores_update(&scores[1], 390));
    assert(!scores_update(&scores[1], 212) && scores[1].best == 390);
    assert(scores_update(&scores[2], 300));
    assert(scores_top(scores, 3) == &scores[1]);

    puts("scores ok");
    return 0;
}
