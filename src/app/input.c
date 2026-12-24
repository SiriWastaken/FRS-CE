#include "input.h"

#include <keypadc.h>

#define BIT_SELECT 0x10
#define BIT_BACK   0x20
#define BIT_ZOOM   0x40
#define BIT_SECOND 0x100
#define BIT_SPECIAL 0x200

action_t input_poll(void)
{
    /* Starts "all held" so the ENTER that launched the program is not read as a menu choice. */
    static uint16_t previous = 0xFFFF;

    kb_Scan();
    uint16_t now = kb_Data[7] & (kb_Up | kb_Down | kb_Left | kb_Right);
    if (kb_Data[6] & kb_Enter)
        now |= BIT_SELECT;
    if (kb_Data[1] & kb_2nd)
        now |= BIT_SECOND;
    if (kb_Data[6] & kb_Clear)
        now |= BIT_BACK;
    if (kb_Data[1] & kb_Zoom)
        now |= BIT_ZOOM;
    if (kb_Data[3] & kb_GraphVar)
        now |= BIT_SPECIAL;

    uint16_t pressed = now & ~previous;
    previous = now;

    if (pressed & BIT_BACK)   return ACTION_BACK;
    if (pressed & BIT_SELECT) return ACTION_SELECT;
    if (pressed & BIT_SECOND) return ACTION_SECOND;
    if (pressed & kb_Up)      return ACTION_UP;
    if (pressed & kb_Down)    return ACTION_DOWN;
    if (pressed & kb_Left)    return ACTION_LEFT;
    if (pressed & kb_Right)   return ACTION_RIGHT;
    if (pressed & BIT_ZOOM)   return ACTION_ZOOM;
    if (pressed & BIT_SPECIAL) return ACTION_SPECIAL;
    return ACTION_NONE;
}

/* Right thumb drives, left thumb turns (2nd, MODE), shoots (ALPHA) and moves the hopper (X,T,0,n, beside ALPHA).
   The keypad has no diodes, so three held keys on two rows and two columns make a fourth appear.
   These share no column with the arrows. ZOOM does, but only WINDOW, TRACE or GRAPH can appear. */
drive_t input_drive(void)
{
    uint8_t arrows = kb_Data[7];
    return (drive_t){
        .x = !!(arrows & kb_Right) - !!(arrows & kb_Left),
        .y = !!(arrows & kb_Up) - !!(arrows & kb_Down),
        .turn = !!(kb_Data[1] & kb_2nd) - !!(kb_Data[1] & kb_Mode),
        .shoot = kb_Data[2] & kb_Alpha,
    };
}

void input_wait_release(void)
{
    while (kb_AnyKey())
        ;
}
