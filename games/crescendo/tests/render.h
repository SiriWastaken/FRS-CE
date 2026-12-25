/* Used by tests/test_render.c: random driving seldom fills the amp or finds the stage. */
#define TEST_RARE(sim) do { \
    static const int16_t places[][2] = { { 180, 162 }, { 215, 120 }, { 72, 300 }, { 560, 60 }, { 60, 218 } }; \
    const int place = rand() % 25; \
    if (rand() % 6 == 0) \
        (sim)->match.banked = 2; \
    if (place < 5) { \
        (sim)->robot.body.x = field_x(places[place][0] * 8, (sim)->robot.alliance) << 8; \
        (sim)->robot.body.y = places[place][1] * 8 << 8; \
    } \
} while (0)
