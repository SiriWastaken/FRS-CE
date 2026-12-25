#include "aim.h"

#include <stdlib.h>

#define AIMED 12 /* within about 3 degrees: the sine, times 256 */

int distance_to(int dx, int dy)
{
    int ax = abs(dx), ay = abs(dy);
    return ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8; /* within 7% */
}

int aim_spin(angle_t heading, int dx, int dy, int max_spin, bool *aimed)
{
    int c = trig_cos(heading), s = trig_sin(heading);
    int distance = distance_to(dx, dy);
    int sine = distance ? (c * dy - s * dx) / distance : 0;

    if (c * dx + s * dy < 0) { /* facing away */
        *aimed = false;
        return sine < 0 ? -max_spin : max_spin;
    }
    *aimed = abs(sine) <= AIMED;
    return abs(sine) <= 1 ? 0 : sine * 10; /* one quarter of the error per step */
}
