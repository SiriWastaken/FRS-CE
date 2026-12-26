#include "game.h"

#include <stddef.h>
#include <ti/sprintf.h>

const game_info_t game_info = {
    .title = "TEMPLATE",
    .season = "Your season",
    .save = "FRSHITEM",
    .play = "PLAY",
    .about = {
        "FRS-CE for the TI-84 Plus CE",
        "A starting point for a new game.",
        "See games/template/README.md.",
        "",
        "Unofficial. Built with the CE C",
        "toolchain.",
    },
};

const game_help_t game_help[] = {
    { "Arrows", "Drive" },
    { "2nd / Mode", "Turn left / right" },
    { "Zoom", "Change the view" },
    { "Clear", "Quit" },
};

uint8_t game_help_count(const robot_spec_t *spec)
{
    (void)spec;
    return 4;
}

const char *game_stat(uint8_t row, const robot_spec_t *spec, char *value)
{
    switch (row) {
    case 0:
        boot_sprintf(value, "%u.%u ft/s", spec->speed / 10u, spec->speed % 10u);
        return "Speed";
    case 1:
        boot_sprintf(value, "%u ft/s2", (unsigned)spec->accel);
        return "Acceleration";
    case 2:
        boot_sprintf(value, "%u x %u in", (unsigned)spec->length, (unsigned)spec->width);
        return "Size";
    default:
        return NULL;
    }
}

const char *game_phase_name(uint8_t phase)
{
    static const char *const names[] = { "Ready", "Auto", "Teleop", "Final" };
    return names[phase];
}

bool game_score_lit(const sim_t *sim, alliance_t alliance)
{
    (void)sim, (void)alliance;
    return false;
}

uint16_t game_held(const sim_t *sim)
{
    (void)sim;
    return 0;
}

bool game_held_text(const sim_t *sim, char *text)
{
    (void)sim;
    text[0] = '\0';
    return false;
}

const char *game_note(const sim_t *sim, bool *gold)
{
    (void)sim;
    *gold = false;
    return NULL;
}
