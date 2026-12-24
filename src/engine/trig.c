#include "trig.h"

/* First quarter of a sine wave, 64 steps. */
static const int16_t quarter[65] = {
      0,   6,  13,  19,  25,  31,  38,  44,  50,  56,  62,  68,  74,
     80,  86,  92,  98, 104, 109, 115, 121, 126, 132, 137, 142, 147,
    152, 157, 162, 167, 172, 177, 181, 185, 190, 194, 198, 202, 206,
    209, 213, 216, 220, 223, 226, 229, 231, 234, 237, 239, 241, 243,
    245, 247, 248, 250, 251, 252, 253, 254, 255, 255, 256, 256, 256,
};

int trig_sin(angle_t angle)
{
    uint16_t part = angle & 0x3FFF;
    if (angle & 0x4000)
        part = 0x4000 - part;
    uint8_t i = part >> 8;
    int value = quarter[i];
    if (i < 64)
        value += ((quarter[i + 1] - value) * (part & 0xFF)) >> 8;
    return angle & 0x8000 ? -value : value;
}

int trig_cos(angle_t angle)
{
    return trig_sin(angle + 0x4000);
}
