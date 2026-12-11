/* kmc-flags: -g */
#include "offroad_object.h"
extern float gReciprocals;
extern RacerVec3 gObjBoxCorners[8];

/* Highest Y among the eight points, starting from -gReciprocals. */
float ObjBoxTopY(void)
{
    RacerVec3 *point = gObjBoxCorners;
    s32 i = 7;
    float best = -gReciprocals;
    do {
        if (best < point->y) {
            best = point->y;
        }
        i--;
        point++;
    } while (i >= 0);
    return best;
}
