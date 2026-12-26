#ifndef MENU_H
#define MENU_H

#include <stdbool.h>
#include <stdint.h>

#include "game.h"
#include "scores.h"
#include "view.h"

/* Screen flow and settings. No calculator headers here, so it also builds on a host computer. */

typedef enum { SCREEN_HOME, SCREEN_ROBOTS, SCREEN_GAME, SCREEN_SETTINGS, SCREEN_ABOUT, SCREEN_TIMING, SCREEN_QUIT } screen_t;
typedef enum { ACTION_NONE, ACTION_UP, ACTION_DOWN, ACTION_LEFT, ACTION_RIGHT, ACTION_SELECT, ACTION_SECOND, ACTION_BACK,
               ACTION_ZOOM, ACTION_SPECIAL } action_t;

#define HOME_ITEM_COUNT 4

typedef struct {
    const char *label; /* NULL = the game's own */
    screen_t target;
} menu_item_t;

typedef struct {
    screen_t screen;
    uint8_t selected; /* index into home_items */
    alliance_t alliance;
    uint8_t robot; /* index into robots */
    score_entry_t scores[ROBOT_COUNT]; /* in the order of robots */
    /* SCREEN_GAME */
    view_t view;
    sim_t sim;
    uint8_t fps; /* measured; shown in the corner */
} app_t;

extern const menu_item_t home_items[HOME_ITEM_COUNT];

/* Applies one key action. Returns true when the screen must be redrawn. */
bool menu_handle(app_t *app, action_t action);

#endif
