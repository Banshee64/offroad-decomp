/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct { float x, y, z; } Point3;
extern float D_8006EDC0;
extern Point3 D_801039B8[8];

/* Highest Y among the eight points, starting from -D_8006EDC0. */
float func_8004A464(void)
{
    Point3 *point = D_801039B8;
    s32 i = 7;
    float best = -D_8006EDC0;
    do {
        if (best < point->y) {
            best = point->y;
        }
        i--;
        point++;
    } while (i >= 0);
    return best;
}
