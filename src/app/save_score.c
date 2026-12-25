#include "save_scores.h"

#include <fileioc.h>
#include <string.h>

#include "game.h"

#define APPVAR_NAME = "FRSCESCORES"
#define FORMAT_VERSION = 1

// NOTE TO SELF: PLEASE, FOR THE LOVE OF GOD, TRY NOT TO USE MALLOC AND FREE

void scores_load(score_entry_t scores[], uint8_t count)
{

    for(int i = 0; i < ROBOT_COUNT - 1; i++){
        robots[i].team = scores[i].team;
        scores[i].best = 0;
    }

    uint8_t file = ti_Open(APPVAR_NAME, "r")
    
    // dummy check; if there isn't 
    if(!file) return;

    /*
      for each i from 0 to count - 1:
            copy robots[i].team into scores[i].team
            set scores[i].best to 0

        file = open the AppVar for reading
        if it didn't open: return

        read 1 byte into version
        if that read worked and version is right:
            while reading one saved entry works:
                match = find_entry(scores, count, saved.team)
                if match exists:
                    match's best = saved.best

        close file
        */
}

void scores_save(const score_entry_t scores[], uint8_t count) {

    const uint8_t data[] = {FORMAT_VERSION, (uint8_t)app->best};

    /*
    scores_save(scores, count):
    file = open the AppVar for writing
    if it didn't open: return

    write 1 byte: the version
    write count entries from scores
    archive the file
    close file
    */



}