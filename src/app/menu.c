#include "menu.h"

const menu_item_t home_items[HOME_ITEM_COUNT] = {
    { "PLAY REBUILT", SCREEN_ROBOTS },
    { "SETTINGS", SCREEN_SETTINGS },
    { "ABOUT", SCREEN_ABOUT },
    { "EXIT", SCREEN_QUIT },
};

static bool handle_home(app_t *app, action_t action)
{
    switch (action) {
    case ACTION_UP:
        app->selected = (app->selected + HOME_ITEM_COUNT - 1) % HOME_ITEM_COUNT;
        return true;
    case ACTION_DOWN:
        app->selected = (app->selected + 1) % HOME_ITEM_COUNT;
        return true;
    case ACTION_SELECT:
        app->screen = home_items[app->selected].target;
        return true;
    case ACTION_BACK:
        app->screen = SCREEN_QUIT;
        return true;
    default:
        return false;
    }
}

static bool handle_robots(app_t *app, action_t action)
{
    switch (action) {
    case ACTION_UP:
        app->robot = (app->robot + ROBOT_COUNT - 1) % ROBOT_COUNT;
        return true;
    case ACTION_DOWN:
        app->robot = (app->robot + 1) % ROBOT_COUNT;
        return true;
    case ACTION_SELECT:
        app->screen = SCREEN_GAME;
        view_reset(&app->view);
        sim_reset(&app->sim, app->alliance, &robots[app->robot]);
        return true;
    default:
        return false;
    }
}

bool menu_handle(app_t *app, action_t action)
{
    /* 2nd selects in the menus, but turns the robot in the game. */
    if (action == ACTION_SECOND)
        action = app->screen == SCREEN_GAME ? ACTION_NONE : ACTION_SELECT;

    if (app->screen == SCREEN_HOME)
        return handle_home(app, action);

    if (action == ACTION_BACK) {
        app->screen = app->screen == SCREEN_GAME ? SCREEN_ROBOTS : app->screen == SCREEN_TIMING ? SCREEN_ABOUT : SCREEN_HOME;
        return true;
    }

    if (app->screen == SCREEN_ABOUT && action == ACTION_SELECT) {
        app->screen = SCREEN_TIMING;
        return true;
    }

    if (app->screen == SCREEN_ROBOTS)
        return handle_robots(app, action);

    if (app->screen == SCREEN_GAME) {
        uint8_t phase = app->sim.match.phase;
        if (action == ACTION_ZOOM) {
            view_zoom(&app->view);
            return true;
        }
        if (action == ACTION_SPECIAL)
            return sim_toggle_hopper(&app->sim);
        if (action == ACTION_SELECT && (phase == MATCH_READY || phase == MATCH_DONE)) {
            sim_reset(&app->sim, app->alliance, &robots[app->robot]);
            sim_start(&app->sim);
            return true;
        }
    }

    if (app->screen == SCREEN_SETTINGS) {
        alliance_t before = app->alliance;
        if (action == ACTION_LEFT)
            app->alliance = ALLIANCE_BLUE;
        else if (action == ACTION_RIGHT)
            app->alliance = ALLIANCE_RED;
        else if (action == ACTION_SELECT)
            app->alliance = before == ALLIANCE_BLUE ? ALLIANCE_RED : ALLIANCE_BLUE;
        return app->alliance != before;
    }
    return false;
}
