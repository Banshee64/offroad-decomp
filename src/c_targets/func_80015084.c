/* kmc-flags: -g */
#include "offroad_types.h"

/* Back-face test on four projected vertices (words 3/4 screen x/y): 0 when any
   vertex has word 2 negative, else 1 when both corner cross products (at b and at
   d) show the quad wound away from the viewer. Unsigned arithmetic keeps retail's
   wraparound. */
int GfxQuadBackfacing(int *a, int *b, int *c, int *d) {
    unsigned int ax, bx, by, cx, cy, ay, dx, dy;
    unsigned int first, second, delta;

    first = a[2] | b[2] | c[2] | d[2];
    if ((int)first < 0) {
        return 0;
    }
    ax = a[3];
    bx = b[3];
    cy = c[4];
    by = b[4];
    first = ax - bx;
    delta = cy - by;
    first *= delta;
    cx = c[3];
    ay = a[4];
    delta = cx - bx;
    second = ay - by;
    second *= delta;
    if ((int)(first - second) < 0) {
        dx = d[3];
        dy = d[4];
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
