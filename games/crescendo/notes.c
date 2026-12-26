#include "notes.h"

#include "random.h"

const piece_kind_t note_kinds[1] = { { .radius = NOTE_RADIUS, .hit = FIELD_UNITS(5) } };

void notes_reset(notes_t *notes)
{
    piece_t *note = notes->note;

    random_below(&notes->seed, 1); /* another match every time */
    *notes = (notes_t){ .seed = notes->seed };
    for (uint8_t i = 0; i < 5; i++, note++)
        *note = (piece_t){ PIECE_RESTING, .x = FIELD_LENGTH / 2 << 8, .y = (FIELD_UNITS(29.64) + i * FIELD_UNITS(66)) << 8 };
    for (uint8_t i = 0; i < 3; i++)
        for (uint8_t a = ALLIANCE_BLUE; a <= ALLIANCE_RED; a++, note++)
            *note = (piece_t){ PIECE_RESTING, .x = field_x(FIELD_UNITS(114), a) << 8, .y = (STAGE_Y + i * FIELD_UNITS(57)) << 8 };
}

loose_t notes_loose(notes_t *notes)
{
    return (loose_t){ notes->note, NOTES_MAX, note_kinds };
}
