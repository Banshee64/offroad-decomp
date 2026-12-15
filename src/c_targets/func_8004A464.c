/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_draw.h"

/* Highest Y among the eight points, starting from -gReciprocals[0]. */
float ObjBoxTopY(void)
{
    RacerVec3 *point = gObjBoxCorners;
    s32 i = 7;
    float best = -gReciprocals[0];
    do {
        if (best < point->y) {
            best = point->y;
        }
        i--;
        point++;
    } while (i >= 0);
    return best;
}
