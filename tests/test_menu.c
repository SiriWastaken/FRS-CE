#include <assert.h>
#include <stdio.h>

#include "menu.h"

int main(void)
{
    app_t app = { .screen = SCREEN_HOME };

    /* Nothing pressed: no redraw. Left/right do nothing on the home menu. */
    assert(!menu_handle(&app, ACTION_NONE));
    assert(!menu_handle(&app, ACTION_LEFT));

    /* Selection wraps both ways. */
    assert(menu_handle(&app, ACTION_UP) && app.selected == HOME_ITEM_COUNT - 1);
    assert(menu_handle(&app, ACTION_DOWN) && app.selected == 0);

    /* Every item opens its screen, and BACK returns to the same item. */
    for (uint8_t i = 0; i < HOME_ITEM_COUNT; i++) {
        app.screen = SCREEN_HOME;
        app.selected = i;
        assert(menu_handle(&app, ACTION_SELECT) && app.screen == home_items[i].target);
        if (app.screen != SCREEN_QUIT)
            assert(menu_handle(&app, ACTION_BACK) && app.screen == SCREEN_HOME && app.selected == i);
    }

    /* Settings: left = blue, right = red, select toggles; no redraw when unchanged. */
    app = (app_t){ .screen = SCREEN_SETTINGS, .selected = 1 };
    assert(!menu_handle(&app, ACTION_LEFT));
    assert(menu_handle(&app, ACTION_RIGHT) && app.alliance == ALLIANCE_RED);
    assert(!menu_handle(&app, ACTION_RIGHT));
    assert(menu_handle(&app, ACTION_SELECT) && app.alliance == ALLIANCE_BLUE);

    /* Enter on the about screen opens the timings, and BACK returns to it. */
    app.screen = SCREEN_ABOUT;
    assert(!menu_handle(&app, ACTION_LEFT) && app.screen == SCREEN_ABOUT);
    assert(menu_handle(&app, ACTION_SELECT) && app.screen == SCREEN_TIMING);
    assert(!menu_handle(&app, ACTION_SELECT));
    assert(menu_handle(&app, ACTION_BACK) && app.screen == SCREEN_ABOUT);

    /* The field opens fully zoomed out and only it reacts to zoom. */
    assert(!menu_handle(&app, ACTION_ZOOM));
    app = (app_t){ .screen = SCREEN_HOME, .view = { .zoom = 2 } };
    assert(menu_handle(&app, ACTION_SELECT) && app.screen == SCREEN_ROBOTS);

    /* Up and down go round the robots. Enter plays the chosen one, and BACK returns to the list. */
    assert(menu_handle(&app, ACTION_UP) && app.robot == ROBOT_COUNT - 1);
    assert(menu_handle(&app, ACTION_SELECT) && app.screen == SCREEN_GAME && app.view.zoom == 0);
    assert(app.sim.robot.spec == &robots[ROBOT_COUNT - 1]);
    assert(menu_handle(&app, ACTION_BACK) && app.screen == SCREEN_ROBOTS && app.robot == ROBOT_COUNT - 1);
    assert(menu_handle(&app, ACTION_DOWN) && app.robot == 0);
    assert(menu_handle(&app, ACTION_SELECT) && app.sim.robot.spec == &robots[0]);
    assert(menu_handle(&app, ACTION_ZOOM) && app.view.zoom == 1);

    /* Enter starts the match, does nothing during it, and starts a new one at the end. */
    assert(app.sim.match.phase == MATCH_READY);
    assert(menu_handle(&app, ACTION_SELECT) && app.sim.match.phase == MATCH_AUTO);
    assert(!menu_handle(&app, ACTION_SELECT));
    app.sim.match.phase = MATCH_DONE;
    app.sim.match.score[0] = 5;
    assert(menu_handle(&app, ACTION_SELECT) && app.sim.match.phase == MATCH_AUTO && app.sim.match.score[0] == 0);

    /* The special key moves the hopper, on robots that have one. */
    assert(!menu_handle(&app, ACTION_SPECIAL));
    for (uint8_t i = 0; i < ROBOT_COUNT; i++) {
        app.sim.robot.spec = &robots[i];
        assert(menu_handle(&app, ACTION_SPECIAL) == (robots[i].hopper != 0));
        app.sim.robot.raised = false;
    }

    /* Enter (which can be a ghost press) and 2nd (turn) do nothing during a match. */
    assert(!menu_handle(&app, ACTION_SELECT) && !menu_handle(&app, ACTION_SECOND));
    app = (app_t){ .screen = SCREEN_HOME, .alliance = ALLIANCE_RED };
    assert(menu_handle(&app, ACTION_SECOND) && menu_handle(&app, ACTION_SECOND) && app.screen == SCREEN_GAME);
    assert(app.sim.robot.alliance == ALLIANCE_RED);

    /* BACK on the home menu exits. */
    app.screen = SCREEN_HOME;
    assert(menu_handle(&app, ACTION_BACK) && app.screen == SCREEN_QUIT);

    puts("menu tests passed");
    return 0;
}
