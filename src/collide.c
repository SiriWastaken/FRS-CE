#include "collide.h"

#include <stdlib.h>

int box_reach(const box_t *box)
{
    return box->hx > box->hy ? box->hx + box->hy / 2 : box->hy + box->hx / 2;
}

/* Separating axis test over the two edge directions of each box. */
bool boxes_collide(const box_t *a, const box_t *b, contact_t *contact)
{
    int dx = a->x - b->x, dy = a->y - b->y;
    int rel_c = abs((a->c * b->c + a->s * b->s) >> 8);
    int rel_s = abs((a->s * b->c - a->c * b->s) >> 8);
    const struct { int nx, ny, extent; } axes[4] = {
        { a->c, a->s, (a->hx << 8) + b->hx * rel_c + b->hy * rel_s },
        { -a->s, a->c, (a->hy << 8) + b->hx * rel_s + b->hy * rel_c },
        { b->c, b->s, (b->hx << 8) + a->hx * rel_c + a->hy * rel_s },
        { -b->s, b->c, (b->hy << 8) + a->hx * rel_s + a->hy * rel_c },
    };
    int best = 0;

    for (int i = 0; i < 4; i++) {
        int distance = dx * axes[i].nx + dy * axes[i].ny;
        int overlap = axes[i].extent - abs(distance);
        if (overlap <= 0)
            return false;
        if (i == 0 || overlap < best) {
            best = overlap;
            contact->nx = distance < 0 ? -axes[i].nx : axes[i].nx;
            contact->ny = distance < 0 ? -axes[i].ny : axes[i].ny;
        }
    }
    contact->depth = (best + 255) >> 8;
    return true;
}
