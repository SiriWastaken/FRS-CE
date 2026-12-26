#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "sim.h"

#define T(sixteenths) (((sixteenths) * SIM_STEPS_PER_SECOND + 15) / 16) /* of a second, in steps */

static sim_t sim;
static const drive_t stop, shoot = { .shoot = true };

static void run(const drive_t *drive, int steps)
{
    while (steps--)
        sim_step(&sim, drive);
}

static void put(double x, double y, unsigned heading)
{
    const alliance_t a = sim.robot.alliance;
    sim.robot.body = (body_t){ .x = field_x((int)(x * 8), a) << 8, .y = (int)(y * 8) << 8,
                               .heading = a == ALLIANCE_RED ? 0x8000 - heading : heading };
}

static void begin(alliance_t alliance, const robot_spec_t *spec)
{
    sim_reset(&sim, alliance, spec);
    sim_start(&sim);
}

static void until(match_phase_t phase)
{
    while (sim.match.phase != phase)
        sim_skip(&sim);
}

static void test_clock(void)
{
    match_t match;
    int steps[MATCH_DONE + 1] = { 0 };
    match_start(&match);
    assert(match_seconds(&match) == 15);
    while (match.phase != MATCH_DONE) {
        steps[match.phase]++;
        assert(match_enabled(&match) == (match.phase == MATCH_AUTO || match.phase == MATCH_TELEOP));
        match_step(&match);
        if (match.phase == MATCH_TELEOP && steps[MATCH_TELEOP] == 0)
            assert(match_seconds(&match) == 135);
    }
    assert(steps[MATCH_AUTO] == 15 * SIM_STEPS_PER_SECOND && steps[MATCH_PAUSE] == 3 * SIM_STEPS_PER_SECOND);
    assert(steps[MATCH_TELEOP] == 135 * SIM_STEPS_PER_SECOND && steps[MATCH_SETTLE] == 5 * SIM_STEPS_PER_SECOND);
}

/* Table 6-2 and section 6.5.3. */
static void test_points(alliance_t a)
{
    match_t match;
    match_start(&match);
    match_add_speaker(&match, a);
    match_add_amp(&match, a);
    assert(match.score[a] == 5 + 2 && match.banked == 1);
    match_leave(&match, a);
    match_leave(&match, a);
    assert(match.score[a] == 9);
    assert(!match_amplify(&match));
    while (match.phase == MATCH_AUTO)
        match_step(&match);
    match_add_speaker(&match, a); /* in the pause it still counts for AUTO */
    match_leave(&match, a);
    assert(match.score[a] == 14);
    while (match.phase == MATCH_PAUSE)
        match_step(&match);
    match_leave(&match, a);
    match_add_speaker(&match, a);
    assert(match.score[a] == 16 && !match_amplify(&match));
    for (int i = 0; i < 3; i++)
        match_add_amp(&match, a);
    assert(match.score[a] == 19 && match.banked == 2); /* no more than 2 are saved */

    /* It ends after 4 notes. */
    assert(match_amplify(&match) && !match_amplify(&match) && match.banked == 0);
    match_add_amp(&match, a);
    assert(match.score[a] == 20 && match.banked == 0); /* not saved while amplified */
    for (int i = 0; i < 4; i++)
        match_add_speaker(&match, a);
    assert(match.score[a] == 40 && !match.amplified);
    match_add_speaker(&match, a);
    assert(match.score[a] == 42);

    /* Or after 10 seconds. */
    match_add_amp(&match, a);
    assert(!match_amplify(&match));
    match_add_amp(&match, a);
    assert(match_amplify(&match));
    for (int i = 0; i < 10 * SIM_STEPS_PER_SECOND; i++) {
        assert(match.amplified);
        match_step(&match);
    }
    assert(!match.amplified && match.score[!a] == 0);

    while (match.phase != MATCH_DONE)
        match_step(&match);
    const int score = match.score[a];
    match_add_speaker(&match, a);
    match_add_amp(&match, a);
    assert(match.score[a] == score);
}

static int notes_on_field(void)
{
    int count = 0;
    for (int i = 0; i < NOTES_MAX; i++)
        count += sim.notes.note[i].state != PIECE_NONE;
    return count;
}

static void test_playing(alliance_t a, const robot_spec_t *real)
{
    robot_spec_t sure = *real; /* chance is tested in test_accuracy */
    const robot_spec_t *spec = &sure;
    sure.accuracy = 100;
    /* It starts clear of everything, and its preload scores 5 in AUTO without driving. */
    begin(a, spec);
    const int x = sim.robot.body.x, y = sim.robot.body.y;
    run(&stop, 1);
    assert(sim.robot.body.x == x && sim.robot.body.y == y && sim.robot.note && notes_on_field() == NOTES_STAGED);
    run(&shoot, 3 * SIM_STEPS_PER_SECOND);
    assert(!sim.robot.note && sim.match.score[a] == 5 && sim.match.score[!a] == 0 && notes_on_field() == NOTES_STAGED);

    /* Driving at the middle wing note takes it, and leaves the starting zone. */
    const int out = a == ALLIANCE_RED ? -1 : 1;
    run(&(drive_t){ .x = out }, T(20));
    assert(sim.robot.note && notes_on_field() == NOTES_STAGED - 1 && sim.match.score[a] == 7);

    /* With one on board the next is pushed, not taken. */
    put(114 - spec->length / 2.0 - 12, 161.64, 0);
    run(&(drive_t){ .x = out }, T(12));
    assert(notes_on_field() == NOTES_STAGED - 1);

    /* The amp: 1 point in teleop. Then amplify, and a speaker note is worth 5. */
    until(MATCH_TELEOP);
    run(&stop, SIM_STEPS_PER_SECOND);
    put(72.5, 323.28 - spec->length / 2.0, 0x4000);
    sim.match.score[a] = 0;
    assert(sim_shot(&sim) == SHOT_AMP && !sim_special(&sim));
    const int amp_steps = (spec->amp * SIM_STEPS_PER_SECOND + 99) / 100; /* not a step sooner */
    run(&shoot, amp_steps - 1);
    assert(sim.match.score[a] == 0 && sim.robot.note);
    run(&shoot, 1);
    assert(sim.match.score[a] == 1 && !sim.robot.note);
    run(&stop, 1);
    sim.robot.note = true;
    run(&shoot, amp_steps);
    assert(sim.match.score[a] == 2 && sim_special(&sim) && !sim_special(&sim));
    put(80, 218.42, 0);
    sim.robot.note = true;
    assert(sim_shot(&sim) == SHOT_SPEAKER);
    run(&shoot, T(40));
    assert(sim.match.score[a] == 7);

    /* The source hands out one note a second to an empty robot, until there are none. */
    put(560, 60, 0);
    run(&stop, SIM_STEPS_PER_SECOND);
    assert(!sim.robot.note && sim.source == NOTES_SOURCE);
    for (int i = 0; i < T(40) && !sim.robot.note; i++)
        run(&(drive_t){ .x = out, .y = -1 }, 1);
    assert(sim.robot.note && sim.source == NOTES_SOURCE - 1);
    run(&stop, T(32));
    assert(sim.source == NOTES_SOURCE - 1);
    sim.robot.note = false;
    sim.source = 0;
    run(&stop, T(32));
    assert(!sim.robot.note);

    /* From there Alpha passes. Nothing is scored, and the note does not reach the wing (G414). */
    sim.robot.note = true;
    const int score = sim.match.score[a], before = notes_on_field();
    assert(sim_shot(&sim) == SHOT_PASS);
    run(&shoot, T(60));
    assert(sim.match.score[a] == score && notes_on_field() == before + 1);
    int passed = 0;
    for (int i = 0; i < NOTES_MAX; i++)
        passed += sim.notes.note[i].state == PIECE_RESTING && sim.notes.note[i].y > 260 * 8 << 8 &&
                  field_x(sim.notes.note[i].x >> 8, a) > WING_X && field_x(sim.notes.note[i].x >> 8, a) < FIELD_LENGTH / 2 - 100;
    assert(passed >= 1);

    /* PARK. */
    put(180, 161.6, 0);
    until(MATCH_SETTLE);
    const int end = sim.match.score[a];
    until(MATCH_DONE);
    assert(sim.match.score[a] == end + 1);
    begin(a, spec);
    until(MATCH_DONE);
    assert(sim.match.score[a] == 0);
}

static void test_accuracy(void)
{
    for (int i = 0; i < ROBOT_COUNT; i++) {
        const robot_spec_t *spec = &robots[i];
        assert(spec->speed && spec->accel && spec->range && spec->amp < 100 && spec->delay < 100);
        assert(spec->accuracy <= 100 && spec->moving_hits <= 100 && spec->length <= 40 && spec->width <= 40);
        begin(ALLIANCE_BLUE, spec);
        int scored = 0;
        for (int shot = 0; shot < 2000; shot++) {
            begin(ALLIANCE_BLUE, spec);
            const int steps = (spec->delay * SIM_STEPS_PER_SECOND + 99) / 100;
            run(&shoot, steps - 1);
            assert(sim.robot.note);
            run(&shoot, 1);
            assert(!sim.robot.note);
            run(&stop, T(20));
            scored += sim.match.score[0] == 5;
        }
        assert(abs(scored - spec->accuracy * 20) <= 60 && (spec->accuracy < 100 || scored == 2000));
    }
    /* The range is a real distance to within 7%, as distance_to is. */
    begin(ALLIANCE_BLUE, &robots[1]);
    put(9 / 8.0 + 19 * 12, 218.42, 0);
    assert(sim_shot(&sim) == SHOT_SPEAKER);
    put(9 / 8.0 + 22 * 12, 218.42, 0);
    assert(sim_shot(&sim) == SHOT_PASS);
}

/* Every note from the source can lie on the field, and the robot can still shoot. */
static void test_full_field(alliance_t a)
{
    begin(a, &robots[1]); /* never misses */
    until(MATCH_TELEOP);
    put(560, 60, 0);
    run(&(drive_t){ .x = a == ALLIANCE_RED ? -1 : 1, .y = -1 }, SIM_STEPS_PER_SECOND);
    for (int step = 0; step < 120 * SIM_STEPS_PER_SECOND && (sim.source || sim.robot.note); step++)
        run(&(drive_t){ .x = a == ALLIANCE_RED ? -1 : 1, .y = -1, .shoot = true }, 1);
    assert(!sim.source && !sim.robot.note && notes_on_field() == NOTES_MAX);
    sim.notes.note[0].state = PIECE_NONE; /* the one that goes back into the robot */
    sim.robot.note = true;
    put(80, 218.42, 0);
    const int score = sim.match.score[a];
    run(&shoot, T(40));
    assert(sim.match.score[a] == score + 2);
}

/* The picture has to change when the amplification runs out, even if the robot stands still. */
static void test_amplified_redraw(void)
{
    begin(ALLIANCE_BLUE, &robots[0]);
    until(MATCH_TELEOP);
    run(&stop, T(40));
    sim.match.banked = 2;
    assert(sim_special(&sim));
    while (sim.match.amplified > 1)
        sim_step(&sim, &stop);
    assert(sim_step(&sim, &stop) && !sim.match.amplified);
}

/* Random driving: nothing ends up inside a structure or outside the field, and no note is lost or made. */
static void test_random(void)
{
    int scored = 0, deepest = 0, fed = 0;
    for (int game = 0; game < 40; game++) {
        const alliance_t a = game & 1;
        begin(a, &robots[game / 2 % ROBOT_COUNT]);
        drive_t drive = stop;
        while (!sim_finished(&sim)) {
            if (rand() % 20 == 0)
                drive = (drive_t){ rand() % 3 - 1, rand() % 3 - 1, rand() % 3 - 1, rand() % 3 == 0 };
            if (rand() % 900 == 0)
                sim.match.banked = 2;
            sim_special(&sim);
            const int before = notes_on_field() + sim.robot.note + sim.source, points = sim.match.score[a];
            sim_step(&sim, &drive);
            const int after = notes_on_field() + sim.robot.note + sim.source;
            assert(after == before || (after < before && sim.match.score[a] > points));
            scored += before - after;
            const box_t box = drive_box(&sim.robot.body, sim.robot.spec->length * 4, sim.robot.spec->width * 4);
            contact_t hit;
            assert(box.x - box_extent_x(&box) >= -2 && box.x + box_extent_x(&box) <= FIELD_LENGTH + 2);
            assert(box.y - box_extent_y(&box) >= -2 && box.y + box_extent_y(&box) <= FIELD_WIDTH + 2);
            for (int i = 0; i < FIELD_SOLIDS; i++) {
                if (boxes_collide(&box, &sim.solids[i], &hit) && hit.depth > deepest)
                    deepest = hit.depth;
                for (int n = 0; n < NOTES_MAX; n++) {
                    const piece_t *note = &sim.notes.note[n];
                    const box_t middle = { note->x >> 8, note->y >> 8, 1, 1, 256, 0 };
                    if (note->state == PIECE_RESTING)
                        assert(!boxes_collide(&middle, &sim.solids[i], &hit));
                }
            }
        }
        fed += NOTES_SOURCE - sim.source;
    }
    printf("  40 random matches: %d notes scored, %d from the source, deepest overlap %d/8 in\n", scored, fed, deepest);
    assert(scored > 20 && fed > 5 && deepest <= 32);
}

int main(void)
{
    test_clock();
    for (int a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++) {
        test_points(a);
        for (int i = 0; i < ROBOT_COUNT; i++)
            test_playing(a, &robots[i]);
    }
    test_full_field(ALLIANCE_BLUE);
    test_full_field(ALLIANCE_RED);
    test_amplified_redraw();
    test_accuracy();
    test_random();
    puts("sim tests passed");
    return 0;
}
