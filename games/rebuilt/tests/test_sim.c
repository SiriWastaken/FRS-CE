#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "sim.h"

#define PI 3.14159265358979

static const drive_t idle;

/* A fixed robot, so that changing the real ones does not change what is tested. */
static const robot_spec_t tester = {
    .team = "0", .speed = 141, .accel = 26, .fire_rate = 14, .intake_rate = 50, .capacity = 115,
    .moving_hits = 90, .pass_range = 31, .turrets = 1, .length = 34, .width = 34,
};

/* An endless teleop period with no fuel, for testing the robot alone. */
static void begin(sim_t *sim, alliance_t alliance)
{
    *sim = (sim_t){ 0 };
    sim_reset(sim, alliance, &tester);
    sim->match.phase = MATCH_END_GAME;
    sim->match.steps_left = 65535;
    fuel_clear(&sim->fuel);
    sim->chute[0] = sim->chute[1] = 0;
    sim->robot.fuel = 0;
}

static void run(sim_t *sim, drive_t drive, int steps)
{
    while (steps--)
        sim_step(sim, &drive);
}

/* Steps in a time given in 32nds of a second. */
#define T(ticks) ((ticks) * SIM_STEPS_PER_SECOND / 32)

/* Moves the robot, in inches, and clears its motion. */
static robot_t *place(sim_t *sim, double x, double y, double degrees)
{
    robot_t *r = &sim->robot;
    r->body.x = (int)(x * 8) << 8;
    r->body.y = (int)(y * 8) << 8;
    r->body.heading = (angle_t)(int)(degrees * 65536 / 360);
    r->body.vx = r->body.vy = r->body.spin = 0;
    return r;
}

static double inches(int position) { return position / 2048.0; }
static double speed(const robot_t *r) { return hypot(r->body.vx, r->body.vy) / 2048 * SIM_STEPS_PER_SECOND; }

static box_t box(const robot_t *r)
{
    return (box_t){ r->body.x >> 8, r->body.y >> 8, r->spec->length * 4, r->spec->width * 4, trig_cos(r->body.heading), trig_sin(r->body.heading) };
}

/* Fails if the robot is outside the field or inside a structure. */
static void check_apart(const sim_t *sim)
{
    contact_t hit;
    box_t a = box(&sim->robot);
    int ex = (a.hx * abs(a.c) + a.hy * abs(a.s)) >> 8, ey = (a.hx * abs(a.s) + a.hy * abs(a.c)) >> 8;
    assert(a.x >= ex && a.x <= FIELD_LENGTH - ex && a.y >= ey && a.y <= FIELD_WIDTH - ey);
    for (int j = 0; j < (sim->robot.spec->tall ? SIM_SOLIDS : FUEL_SOLIDS); j++)
        assert(!boxes_collide(&a, &sim->solids[j], &hit) || hit.depth <= FIELD_UNITS(3));
}

static void test_trig(void)
{
    for (int a = 0; a < 65536; a += 37) {
        assert(fabs(trig_sin(a) - 256 * sin(a * PI / 32768)) < 1.6);
        assert(fabs(trig_cos(a) - 256 * cos(a * PI / 32768)) < 1.6);
    }
}

static void test_start(void)
{
    static sim_t sim;
    for (int side = 0; side < 2; side++) {
        begin(&sim, side);
        assert((int)sim.robot.alliance == side);
        check_apart(&sim);
        /* G303: bumpers overlap the robot starting line. */
        double x = inches(sim.robot.body.x), front = (side ? 651.22 - x : x) + 17;
        assert(front > 156.6 && front < 159.91);
        assert(!sim_step(&sim, &idle)); /* nothing moves by itself */
    }
}

static void test_drive(void)
{
    static sim_t sim;
    begin(&sim, ALLIANCE_BLUE);
    robot_t *r = place(&sim, 250, 60, 30);

    run(&sim, (drive_t){ .x = 1 }, T(10)); /* 26 ft/s2 */
    assert(fabs(speed(r) - 312 * 10 / 32.0) < 2);
    run(&sim, (drive_t){ .x = 1 }, T(15));
    assert(fabs(speed(r) - 169.2) < 1 && r->body.vy == 0); /* 14.1 ft/s */
    assert(r->body.heading == (angle_t)(30 * 65536 / 360)); /* swerve: heading is independent */
    run(&sim, idle, T(20));
    assert(speed(r) == 0);

    r = place(&sim, 250, 60, 0);
    run(&sim, (drive_t){ .x = 1, .y = 1 }, T(20));
    assert(fabs(speed(r) - 169.2) < 3);

    r = place(&sim, 325, 60, 0);
    run(&sim, (drive_t){ .turn = 1 }, T(12));
    assert(r->body.spin > 0 && r->body.heading > 0 && r->body.heading < 0x8000 && speed(r) == 0);
}

static void test_obstacles(void)
{
    static sim_t sim;
    begin(&sim, ALLIANCE_BLUE);

    robot_t *r = place(&sim, 300, 60, 0); /* guardrail */
    run(&sim, (drive_t){ .y = -1 }, T(60));
    assert(fabs(inches(r->body.y) - 17) < 0.3 && r->body.vy == 0);

    r = place(&sim, 120, 158.8, 0); /* hub */
    run(&sim, (drive_t){ .x = 1 }, T(60));
    assert(fabs(inches(r->body.x) - (158.6 - 17)) < 0.3);

    r = place(&sim, 90, 147.47, 0); /* tower */
    run(&sim, (drive_t){ .x = -1 }, T(40));
    assert(fabs(inches(r->body.x) - (43.5 + 17)) < 0.3);

    r = place(&sim, 100, 25, 0); /* under the trench arm */
    run(&sim, (drive_t){ .x = 1 }, T(50));
    assert(inches(r->body.x) > 230);

    robot_spec_t tall = tester; /* a tall robot is stopped by the arm, but not by the bump */
    tall.tall = true;
    sim.robot.spec = &tall;
    for (int side = 0; side < 2; side++) {
        r = place(&sim, side ? 651.22 - 100 : 100, side ? 317.69 - 25 : 25, 0);
        run(&sim, (drive_t){ .x = side ? -1 : 1 }, T(50));
        assert(fabs((side ? 651.22 - inches(r->body.x) : inches(r->body.x)) - (180.11 - 17)) < 0.3);
        r = place(&sim, side ? 651.22 - 100 : 100, side ? 317.69 - 98.8 : 98.8, 0);
        run(&sim, (drive_t){ .x = side ? -1 : 1 }, T(80));
        assert((side ? 651.22 - inches(r->body.x) : inches(r->body.x)) > 230);
    }
    sim.robot.spec = &tester;

    for (int side = 0; side < 2; side++) { /* over a bump of either colour, slower */
        r = place(&sim, side ? 651.22 - 120 : 120, side ? 317.69 - 98.8 : 98.8, 0);
        int slowest = 1 << 20;
        for (int i = 0; i < T(60); i++) {
            run(&sim, (drive_t){ .x = side ? -1 : 1 }, 1);
            double x = side ? 651.22 - inches(r->body.x) : inches(r->body.x);
            if (x > 185 && x < 200 && abs(r->body.vx) < slowest)
                slowest = abs(r->body.vx);
        }
        assert(slowest / 2048.0 * SIM_STEPS_PER_SECOND < 108);
    }
}

/* A raised hopper holds more but does not fit the trench. It cannot move while full or under the arm. */
static void test_hopper(void)
{
    static sim_t sim;
    robot_spec_t spec = tester;
    begin(&sim, ALLIANCE_BLUE);
    assert(sim_hopper(&sim) == HOPPER_NONE && !sim_toggle_hopper(&sim));

    spec.capacity = 85;
    spec.hopper = 35;
    sim.robot.spec = &spec;
    robot_t *r = place(&sim, 182, 25, 0);
    assert(sim_capacity(r) == 50 && sim_hopper(&sim) == HOPPER_UNDER_TRENCH && !sim_toggle_hopper(&sim));

    r = place(&sim, 100, 25, 0); /* lowered, it drives through */
    run(&sim, (drive_t){ .x = 1 }, T(50));
    assert(inches(r->body.x) > 230);

    r = place(&sim, 100, 25, 0);
    assert(sim_toggle_hopper(&sim) && sim_capacity(r) == 85);
    run(&sim, (drive_t){ .x = 1 }, T(50));
    assert(fabs(inches(r->body.x) - (180.11 - 17)) < 0.3);

    r->fuel = 51;
    assert(sim_hopper(&sim) == HOPPER_TOO_FULL && !sim_toggle_hopper(&sim));
    r->fuel = 50;
    assert(sim_toggle_hopper(&sim) && !r->raised);

    sim.match.phase = MATCH_PAUSE; /* disabled */
    assert(!sim_toggle_hopper(&sim));

    begin(&sim, ALLIANCE_BLUE); /* intake stops at the lowered limit */
    fuel_reset(&sim.fuel, sim.solids);
    sim.robot.spec = &spec;
    r = place(&sim, 250, 110, 0);
    r->fuel = 45;
    run(&sim, (drive_t){ .x = 1 }, T(34));
    assert(r->fuel == 50);
}

/* The solver must hold up against anything the keys can do, for any shape of robot. */
static void test_random_driving(void)
{
    static sim_t sim;
    robot_spec_t shape = tester;
    shape.speed = 167; /* the fastest robot */
    shape.accel = 34;
    for (int kind = 0; kind < 4; kind++) {
        shape.length = kind & 1 ? 40 : 28;
        shape.width = kind & 1 ? 28 : 40;
        shape.tall = kind >= 2;
        begin(&sim, ALLIANCE_BLUE);
        sim_reset(&sim, ALLIANCE_BLUE, &shape);
        sim.match.phase = MATCH_END_GAME;
        drive_t drive = idle;
        for (int i = 0; i < 80000; i++) {
            if (rand() % 25 == 0)
                drive = (drive_t){ rand() % 3 - 1, rand() % 3 - 1, rand() % 3 - 1, false };
            sim.match.steps_left = 65535;
            sim_step(&sim, &drive);
            check_apart(&sim);
        }
    }
}

static int resting(const fuel_t *fuel)
{
    int total = 0;
    for (int row = 0; row < FUEL_ROWS; row++)
        for (int column = 0; column < FUEL_COLUMNS; column++)
            if (fuel->tiles[row][column] != FUEL_BLOCKED)
                total += fuel->tiles[row][column];
    return total;
}

static int count_fuel(const sim_t *sim)
{
    int total = resting(&sim->fuel) + sim->fuel.moving_count;
    for (int a = 0; a < 2; a++)
        total += sim->chute[a] + sim->fuel.hub_queue[a];
    return total + sim->robot.fuel;
}

/* Tiles are closed exactly where a structure keeps fuel out, alike for both alliances. Fuel that stops anywhere,
   even in an overfull tile or beside a structure, ends up in an open tile near by. */
static void test_tiles(void)
{
    static sim_t sim;
    begin(&sim, ALLIANCE_BLUE);
    fuel_t *fuel = &sim.fuel;
    int closed = 0;
    for (int row = 0; row < FUEL_ROWS; row++)
        for (int column = 0; column < FUEL_COLUMNS; column++) {
            int x = fuel_tile_x(column) + FUEL_TILE / 2, y = fuel_tile_y(row) + FUEL_TILE / 2;
            bool inside = false;
            for (int i = 0; i < FUEL_SOLIDS; i++)
                inside |= abs(x - sim.solids[i].x) < sim.solids[i].hx + 20 && abs(y - sim.solids[i].y) < sim.solids[i].hy + 20;
            assert(!inside || fuel->tiles[row][column] == FUEL_BLOCKED);
            closed += fuel->tiles[row][column] == FUEL_BLOCKED;
            assert(fuel->tiles[row][column] == fuel->tiles[FUEL_ROWS - 1 - row][FUEL_COLUMNS - 1 - column]);
        }
    assert(closed > 50 && closed < 200);

    for (int x = 0; x <= FIELD_LENGTH; x += 29)
        for (int y = 0; y <= FIELD_WIDTH; y += 31) {
            const int count = x % 3 ? 1 : 3;
            if (abs(x - (sim.robot.body.x >> 8)) < FIELD_UNITS(40) && abs(y - (sim.robot.body.y >> 8)) < FIELD_UNITS(40))
                continue; /* the robot would take it */
            fuel_clear(fuel);
            for (int i = 0; i < count; i++)
                fuel_launch(fuel, x << 8, y << 8, 0, 0, 0);
            run(&sim, idle, 1);
            assert(!fuel->moving_count && resting(fuel) == count);
            for (int row = 0; row < FUEL_ROWS; row++)
                for (int column = 0; column < FUEL_COLUMNS; column++)
                    if (fuel->tiles[row][column] && fuel->tiles[row][column] != FUEL_BLOCKED) {
                        int dx = abs(fuel_tile_x(column) + FUEL_TILE / 2 - x), dy = abs(fuel_tile_y(row) + FUEL_TILE / 2 - y);
                        /* a hub's middle is 23.5 in from its sides */
                        assert(dx < FIELD_UNITS(45) && dy < FIELD_UNITS(45) && (dx < FIELD_UNITS(20) || dy < FIELD_UNITS(20)));
                    }
        }

    fuel_clear(fuel); /* overfull */
    for (int i = 0; i < 504; i++) {
        fuel_launch(fuel, 2600 << 8, 1300 << 8, 0, 0, 0);
        run(&sim, idle, 1);
    }
    assert(resting(fuel) == 504);
}

static void test_clock(void)
{
    /* Table 6-2 timer values and table 6-3 hub status, with blue ahead after AUTO. */
    static const struct { int phase, start, blue, red; } expected[] = {
        { MATCH_AUTO, 20, 1, 1 }, { MATCH_PAUSE, 0, 1, 1 }, { MATCH_TRANSITION, 140, 1, 1 },
        { MATCH_SHIFT_1, 130, 0, 1 }, { MATCH_SHIFT_2, 105, 1, 0 }, { MATCH_SHIFT_3, 80, 0, 1 },
        { MATCH_SHIFT_4, 55, 1, 0 }, { MATCH_END_GAME, 30, 1, 1 }, { MATCH_SETTLE, 0, 1, 1 },
    };
    match_t match;
    int steps = 0;
    match_start(&match);
    match_add_fuel(&match, ALLIANCE_BLUE);
    for (int i = 0; i < 9; i++) {
        assert(match.phase == expected[i].phase && match_seconds(&match) == expected[i].start);
        assert(match_hub_active(&match, ALLIANCE_BLUE) == expected[i].blue);
        assert(match_hub_active(&match, ALLIANCE_RED) == expected[i].red);
        if (match.phase == MATCH_SHIFT_1) {
            /* An inactive hub counts for 3 more seconds, then not at all. */
            match_t late = match;
            match_add_fuel(&late, ALLIANCE_BLUE);
            assert(late.score[ALLIANCE_BLUE] == 2);
            for (int j = 0; j < 3 * SIM_STEPS_PER_SECOND; j++)
                match_step(&late, 0);
            match_add_fuel(&late, ALLIANCE_BLUE);
            match_add_fuel(&late, ALLIANCE_RED);
            assert(late.score[ALLIANCE_BLUE] == 2 && late.score[ALLIANCE_RED] == 1);
        }
        int phase = match.phase;
        while (match.phase == phase) {
            match_step(&match, 0);
            steps++;
        }
    }
    assert(match.phase == MATCH_DONE && steps == (20 + 3 + 140 + 3) * SIM_STEPS_PER_SECOND);

    for (int coin = 0; coin < 2; coin++) { /* AUTO tie */
        match_start(&match);
        while (match.phase != MATCH_SHIFT_1)
            match_step(&match, coin);
        assert(match.first_inactive == coin);
    }
}

static void test_intake(void)
{
    static sim_t sim;
    for (int backwards = 0; backwards < 2; backwards++) {
        begin(&sim, ALLIANCE_BLUE);
        fuel_reset(&sim.fuel, sim.solids);
        int placed = resting(&sim.fuel);
        robot_t *r = place(&sim, 250, 110, backwards ? 180 : 0);
        run(&sim, (drive_t){ .x = 1 }, T(34));
        assert(backwards ? r->fuel == 0 : r->fuel > 32 && r->fuel <= 34 * 50 / 32 + 4); /* front only, 50 a second */
        assert(resting(&sim.fuel) == placed - r->fuel);
        /* Whatever was not taken has been pushed out of the robot. */
        box_t b = box(r);
        for (int row = 0; row < FUEL_ROWS; row++)
            for (int column = 0; column < FUEL_COLUMNS; column++)
                assert(!sim.fuel.tiles[row][column] || abs(fuel_tile_x(column) + FUEL_TILE / 2 - b.x) > b.hx ||
                       abs(fuel_tile_y(row) + FUEL_TILE / 2 - b.y) > b.hy);
    }

    robot_spec_t fast = tester; /* the sides only push, even on the fastest robot */
    fast.speed = 167;
    fast.accel = 34;
    for (int side = -1; side <= 1; side += 2)
        for (int y = 60; y < 260; y += 7) {
            begin(&sim, ALLIANCE_BLUE);
            fuel_reset(&sim.fuel, sim.solids);
            sim.robot.spec = &fast;
            robot_t *r = place(&sim, 240, y, side * 90);
            run(&sim, (drive_t){ .x = 1 }, T(50));
            assert(r->fuel == 0);
        }

    begin(&sim, ALLIANCE_BLUE); /* stops at capacity */
    fuel_reset(&sim.fuel, sim.solids);
    robot_t *r = place(&sim, 250, 110, 0);
    r->fuel = 110;
    run(&sim, (drive_t){ .x = 1 }, T(34));
    assert(r->fuel == 115);

    for (int side = 0; side < 2; side++) { /* the outpost feeds its own alliance only */
        for (int own = 0; own < 2; own++) {
            begin(&sim, side);
            sim.chute[0] = sim.chute[1] = 24;
            bool red_end = side == own;
            r = red_end ? place(&sim, 651.22 - 17, 317.69 - 26, 0) : place(&sim, 17, 26, 180);
            run(&sim, idle, T(200));
            assert(r->fuel == (red_end == (side == ALLIANCE_RED) ? 24 : 0));
        }
    }
}

static void test_shoot(void)
{
    static sim_t sim;
    static const double spots[][2] = { { 90, 60 }, { 141, 98.8 }, { 30, 30 }, { 120, 290 }, { 175, 25 } };
    for (int side = 0; side < 2; side++) {
        for (int i = 0; i < 5; i++) {
            begin(&sim, side);
            double x = spots[i][0], y = spots[i][1];
            robot_t *r = place(&sim, side ? 651.22 - x : x, side ? 317.69 - y : y, 77);
            r->fuel = 60;
            run(&sim, (drive_t){ .shoot = true }, 4 * SIM_STEPS_PER_SECOND);
            assert(abs(60 - r->fuel - 4 * 14) <= 1); /* 14 a second */
            assert(r->body.heading == (angle_t)(77 * 65536 / 360)); /* the turret aims, not the robot */
            run(&sim, (drive_t){ .shoot = true }, T(400));
            assert(r->fuel == 0 && sim.match.score[side] == 60 && sim.match.score[!side] == 0);
            assert(count_fuel(&sim) == 60); /* and it all came back out */
        }
    }

    /* Shooting on the move: about 90% go in, with the robot really moving. */
    begin(&sim, ALLIANCE_BLUE);
    robot_t *r = place(&sim, 100, 60, 0);
    for (int i = 0; i < 4000; i++) {
        r->fuel = 100;
        sim.match.steps_left = 65535;
        fuel_clear(&sim.fuel);
        run(&sim, (drive_t){ .y = i / T(40) % 2 ? -1 : 1, .shoot = true }, 1);
    }
    int shots = 4000 * 14 / SIM_STEPS_PER_SECOND;
    printf("  on the move: %d of %d scored\n", sim.match.score[0], shots);
    assert(sim.match.score[0] > shots * 0.87 && sim.match.score[0] < shots * 0.94);
}

/* Without a turret the robot turns itself, and only fires once it faces the target. */
static void test_chassis_aim(void)
{
    static sim_t sim;
    robot_spec_t fixed = tester;
    fixed.turrets = 0;
    for (int side = 0; side < 2; side++) {
        for (int degrees = 0; degrees < 360; degrees += 30) {
            begin(&sim, side);
            sim.robot.spec = &fixed;
            robot_t *r = place(&sim, side ? 651.22 - 90 : 90, side ? 317.69 - 60 : 60, degrees);
            r->fuel = 20;
            double aim = atan2(158.8 - 60, 182.1 - 90) + side * PI;
            for (int i = 0; i < T(200); i++) {
                int before = r->fuel;
                run(&sim, (drive_t){ .shoot = true }, 1);
                double error = remainder(r->body.heading * PI / 32768 - aim, 2 * PI);
                assert(r->fuel == before || fabs(error) < 0.08);
            }
            assert(r->fuel == 0 && sim.match.score[side] == 20);

            angle_t before = r->body.heading; /* the turn keys win over aiming */
            run(&sim, (drive_t){ .shoot = true, .turn = degrees % 60 ? 1 : -1 }, T(8));
            int16_t turned = r->body.heading - before;
            assert(degrees % 60 ? turned > 4000 : turned < -4000);
        }
    }
}

/* From anywhere in the neutral zone, passes land in the robot's own alliance zone. */
static void test_pass(void)
{
    static sim_t sim;
    for (int side = 0; side < 2; side++) {
        for (int x = 225; x <= 425; x += 40) {
            begin(&sim, side);
            robot_t *r = place(&sim, side ? 651.22 - x : x, 60, 0);
            r->fuel = 28;
            run(&sim, (drive_t){ .x = side ? 1 : -1, .shoot = true }, 1); /* also while moving */
            run(&sim, (drive_t){ .shoot = true }, T(200));
            assert(r->fuel == 0 && sim.match.score[0] + sim.match.score[1] == 0 && resting(&sim.fuel) == 28);
            for (int row = 0; row < FUEL_ROWS; row++)
                for (int column = 0; column < FUEL_COLUMNS; column++) {
                    int x = fuel_tile_x(column) + FUEL_TILE / 2;
                    uint8_t count = sim.fuel.tiles[row][column];
                    assert(!count || count == FUEL_BLOCKED || (side ? FIELD_LENGTH - x : x) < 158.6 * 8);
                }
        }
    }
}

/* G407: no pass may drop into the robot's own hub, even from straight across the field. */
static void test_far_pass(void)
{
    static sim_t sim;
    for (int x = 200; x < 634; x += 6) {
        begin(&sim, ALLIANCE_BLUE);
        robot_t *r = place(&sim, x, 158.8, 180);
        r->fuel = 40;
        run(&sim, (drive_t){ .shoot = true }, T(300));
        assert(sim.match.score[ALLIANCE_BLUE] == 0);
    }
}

/* The player drives in AUTO and TELEOP. The robot is disabled between them and after the buzzer. */
static void test_enabled(void)
{
    static sim_t sim;
    const drive_t held = { .x = 1, .shoot = true };
    for (int phase = MATCH_AUTO; phase <= MATCH_SETTLE; phase++) {
        bool enabled = phase != MATCH_PAUSE && phase != MATCH_SETTLE;
        begin(&sim, ALLIANCE_BLUE);
        robot_t *r = place(&sim, 100, 60, 0);
        r->fuel = 8;
        sim.match.phase = phase;
        sim.match.steps_left = 3 * SIM_STEPS_PER_SECOND;
        int x = r->body.x;
        run(&sim, held, T(20));
        assert((r->body.x != x) == enabled && (r->fuel != 8) == enabled);
    }

    /* Skipped steps still run the clock. */
    sim_reset(&sim, ALLIANCE_BLUE, &tester);
    sim_start(&sim);
    for (int i = 0; i < 20 * SIM_STEPS_PER_SECOND; i++)
        i % 3 ? sim_skip(&sim) : (void)sim_step(&sim, &idle);
    assert(sim.match.phase == MATCH_PAUSE);
}

/* Whole matches with a random driver: no fuel appears or disappears. */
static void test_match(void)
{
    static sim_t sim;
    for (int game = 0; game < 12; game++) {
        sim_reset(&sim, game % 2, &tester);
        assert(count_fuel(&sim) == FUEL_TOTAL && !sim_step(&sim, &idle));
        sim_start(&sim);
        drive_t drive = idle;
        while (sim.match.phase != MATCH_DONE) {
            if (rand() % 20 == 0)
                drive = (drive_t){ rand() % 3 - 1, rand() % 3 - 1, rand() % 3 - 1, rand() % 3 == 0 };
            sim_step(&sim, &drive);
            assert(count_fuel(&sim) == FUEL_TOTAL && sim.robot.fuel <= sim.robot.spec->capacity);
            check_apart(&sim);
        }
    }
}

int main(void)
{
    test_clock();
    test_tiles();
    test_intake();
    test_shoot();
    test_chassis_aim();
    test_pass();
    test_far_pass();
    test_enabled();
    test_match();
    test_trig();
    test_start();
    test_drive();
    test_obstacles();
    test_hopper();
    test_random_driving();
    puts("sim tests passed");
    return 0;
}
