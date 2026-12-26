#include "random.h"

int random_below(uint16_t *seed, int limit)
{
    uint16_t s = *seed ? *seed : 610; /* it would stay 0 */
    s ^= (unsigned)s << 7;
    s ^= s >> 9;
    s ^= (unsigned)s << 8;
    *seed = s;
    return s % limit;
}
