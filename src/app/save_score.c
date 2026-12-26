#include "save_scores.h"

#include <fileioc.h>
#include <string.h>

#include "game.h"

#define APPVAR_NAME game_info.save /* each game has its own */
#define FORMAT_VERSION 2 /* raise it whenever score_entry_t changes */

void scores_load(score_entry_t scores[], uint8_t count)
{
    for (uint8_t i = 0; i < count; i++) {
        strcpy(scores[i].team, robots[i].team);
        scores[i].best = 0;
    }

    uint8_t file = ti_Open(APPVAR_NAME, "r");
    if (!file)
        return;

    uint8_t version;
    if (ti_Read(&version, sizeof version, 1, file) == 1 && version == FORMAT_VERSION) {
        score_entry_t saved;
        while (ti_Read(&saved, sizeof saved, 1, file) == 1) {
            score_entry_t *match = find_entry(scores, count, saved.team);
            if (match)
                match->best = saved.best;
        }
    }
    ti_Close(file);
}

void scores_save(const score_entry_t scores[], uint8_t count)
{
    const uint8_t version = FORMAT_VERSION;

    uint8_t file = ti_Open(APPVAR_NAME, "w");
    if (!file)
        return;

    ti_Write(&version, sizeof version, 1, file);
    ti_Write(scores, sizeof scores[0], count, file);
    ti_SetArchiveStatus(true, file);
    ti_Close(file);
}
