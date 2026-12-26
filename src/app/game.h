#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

#include "sim.h"

/* What a game provides besides its rules: the words on the screen. Each game implements this in its game.c.
   games/template/README.md lists everything else the shared code needs from a game. No calculator headers. */

#define GAME_ABOUT_LINES 6

typedef struct {
    const char *title;  /* on the home screen, as large as fits: at most 18 letters */
    const char *season;
    const char *save;   /* AppVar for the best scores: at most 8 capital letters, different in every game */
    const char *play;   /* the first menu item */
    bool teamwork;      /* both robots play for one score, as in VEX IQ: only that one is shown */
    const char *about[GAME_ABOUT_LINES];
} game_info_t;

extern const game_info_t game_info;

/* One line of the panel shown before a match. */
typedef struct { const char *key, *action; } game_help_t;
extern const game_help_t game_help[];
uint8_t game_help_count(const robot_spec_t *spec); /* at most 6 */

/* Writes one figure of the robot select screen to `value`, at most 23 letters. Returns its label, or NULL after the last. */
const char *game_stat(uint8_t row, const robot_spec_t *spec, char *value);

const char *game_phase_name(uint8_t phase);

/* True if this alliance's score gets a gold bar. */
bool game_score_lit(const sim_t *sim, alliance_t alliance);

/* What the robot holds: a number that changes with the text, and the text, at most 23 letters.
   game_held_text returns true for gold. */
uint16_t game_held(const sim_t *sim);
bool game_held_text(const sim_t *sim, char *text);

/* A note in the bottom left of the field, or NULL. Always the same pointer for the same words. */
const char *game_note(const sim_t *sim, bool *gold);

#endif
