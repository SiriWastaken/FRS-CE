#include <sys/timers.h>
#include <time.h>

#include "input.h"
#include "menu.h"
#include "render.h"
#include "save_scores.h"
#include "settings.h"
#include "timing.h"
#define STEP_TICKS (CLOCKS_PER_SEC / SIM_STEPS_PER_SECOND)
#define MAX_STEPS 4 /* physics steps per frame. Past this the robot slows down, but the match clock keeps real time */

/* Runs the steps that are due since *last. Returns true if there is something new to draw. */
static bool run_simulation(sim_t *sim, clock_t *last)
{
    const drive_t drive = input_drive();
    bool changed = false;

    for (uint8_t steps = 0; clock() - *last >= STEP_TICKS; steps++) {
        *last += STEP_TICKS;
        if (steps < MAX_STEPS) {
            changed |= sim_step(sim, &drive);
        } else {
            sim_skip(sim);
            changed = true;
        }
    }
    return changed;
}

int main(void)
{
    static app_t app; /* too big for the stack; zero is the home screen with blue selected */
    clock_t last = clock();

    settings_load(&app);
    scores_load(app.scores, ROBOT_COUNT);
    bool new_record = false;
    alliance_t saved = app.alliance;
    clock_t busy = 0;
    uint8_t frames = 0;

    render_begin();
    render_app(&app);
    while (app.screen != SCREEN_QUIT) {
        clock_t start = clock();
        timing_begin();
        bool redraw = menu_handle(&app, input_poll());
        if (app.screen == SCREEN_GAME) {
            const robot_t *robot = &app.sim.robot;
            const bool was_finished = sim_finished(&app.sim);
            redraw |= run_simulation(&app.sim, &last);
            if (!was_finished && sim_finished(&app.sim)) /* once per match, not on every loop after it */
                new_record |= scores_update(&app.scores[app.robot], app.sim.match.score[app.sim.robot.alliance]);
            view_follow(&app.view, robot->body.x >> 8, robot->body.y >> 8);
            timing_mark(TIME_PHYSICS);
        } else {
            last = clock();
        }
        if (redraw) {
            render_app(&app);
            if (app.screen == SCREEN_GAME)
                timing_end(app.view.zoom);
            busy += clock() - start;
            if (++frames == 16) { /* an average reads better, and keeps the footer from changing every frame */
                unsigned fps = 16L * CLOCKS_PER_SEC / (busy + 1);
                app.fps = fps > SIM_STEPS_PER_SECOND ? SIM_STEPS_PER_SECOND : fps; /* nothing moves more often than that */
                busy = frames = 0;
            }
        } else
            msleep(5); /* also debounces the keypad */
    }
    input_wait_release();
    render_end();

    if (app.alliance != saved)
        settings_save(&app);
    if (new_record)
        scores_save(app.scores, ROBOT_COUNT);
    return 0;

}

