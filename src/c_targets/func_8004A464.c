/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct { float x, y, z; } Point3;
extern float gReciprocals;
extern Point3 gObjBoxCorners[8];

/* Highest Y among the eight points, starting from -gReciprocals. */
float ObjBoxTopY(void)
{
    Point3 *point = gObjBoxCorners;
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
