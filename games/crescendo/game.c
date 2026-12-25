#include "game.h"

#include <stddef.h>
#include <ti/sprintf.h>

const game_info_t game_info = {
    .title = "CRESCENDO",
    .season = "2024 season",
    .play = "PLAY",
    .about = {
        "FRS-CE for the TI-84 Plus CE",
        "A native, offline robot simulator",
        "for the 2024 FRC game, CRESCENDO.",
        "Its robots are made-up examples.",
        "Unofficial. Built with the CE C",
        "toolchain.",
    },
};

const game_help_t game_help[] = {
    { "Arrows", "Drive" },
    { "2nd / Mode", "Turn left / right" },
    { "Alpha (hold)", "Shoot, amp or pass" },
    { "X,T,0,n", "Amplify" },
    { "Zoom", "Change the view" },
    { "Clear", "Quit" },
};

uint8_t game_help_count(const robot_spec_t *spec)
{
    (void)spec;
    return 6;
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
        boot_sprintf(value, "%u ft", (unsigned)spec->range);
        return "Range";
    case 3:
        boot_sprintf(value, "%u.%u s", spec->ready / 10u, spec->ready % 10u);
        return "Ready to fire";
    case 4:
        boot_sprintf(value, "%u%%", (unsigned)spec->moving_hits);
        return "Shoot on move";
    case 5:
        boot_sprintf(value, "%s", spec->turrets ? "Turret" : "Chassis");
        return "Aims with";
    case 6:
        boot_sprintf(value, "%u x %u in", (unsigned)spec->length, (unsigned)spec->width);
        return "Size";
    default:
        return NULL;
    }
}

const char *game_phase_name(uint8_t phase)
{
    static const char *const names[] = { "Ready", "Auto", "Auto", "Teleop", "Final", "Final" };
    return names[phase];
}

bool game_score_lit(const sim_t *sim, alliance_t alliance)
{
    return sim->match.amplified && sim->robot.alliance == alliance;
}

/* The robot is empty, or holds a note that Alpha would send somewhere. */
uint16_t game_held(const sim_t *sim)
{
    return sim->robot.note ? 1 + sim_shot(sim) : 0;
}

bool game_held_text(const sim_t *sim, char *text)
{
    static const char *const words[] = { "No note", "Note: shoot", "Note: amp", "Note: pass" };
    const uint16_t held = game_held(sim);
    boot_sprintf(text, "%s", words[held]);
    return held;
}

const char *game_note(const sim_t *sim, bool *gold)
{
    const match_t *match = &sim->match;
    *gold = match->amplified || match->banked == 2;
    if (match->amplified)
        return "AMPLIFIED: speaker notes score 5";
    if (match->banked == 2)
        return "Amp 2/2: press X,T,0,n to amplify";
    return match->banked ? "Amp 1/2" : NULL;
}
