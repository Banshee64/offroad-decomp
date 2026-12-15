/* kmc-flags: -g */
#include "offroad_draw.h"

/* Back-face test on four projected vertices (sx, sy): 0 when any
   vertex has a negative depth z, else 1 when both corner cross products (at b and at
   d) show the quad wound away from the viewer. Unsigned arithmetic keeps retail's
   wraparound. */
int GfxQuadBackfacing(DrawVertex *a, DrawVertex *b, DrawVertex *c, DrawVertex *d) {
    unsigned int ax, bx, by, cx, cy, ay, dx, dy;
    unsigned int first, second, delta;

    first = a->z | b->z | c->z | d->z;
    if ((int)first < 0) {
        return 0;
    }
    ax = a->sx;
    bx = b->sx;
    cy = c->sy;
    by = b->sy;
    first = ax - bx;
    delta = cy - by;
    first *= delta;
    cx = c->sx;
    ay = a->sy;
    delta = cx - bx;
    second = ay - by;
    second *= delta;
    if ((int)(first - second) < 0) {
        dx = d->sx;
        dy = d->sy;
        first = ax - dx;
        delta = cy - dy;
        first *= delta;
        delta = cx - dx;
        second = ay - dy;
        second *= delta;
        return (int)(first - second) >= 0;
    }
    return 0;
}
