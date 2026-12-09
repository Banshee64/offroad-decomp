/* kmc-flags: -g */
/* Two projected angles relative to the object's stored orientation. */
#include "offroad_dma_matching.h"
extern s32 AngleAtan2Lerp(float, float);
void ObjGroundTiltAngles(u32 *object, float *vector, float *first, float *second)
{
    s32 a = AngleAtan2Lerp(vector[8], vector[7]);
    s32 b = AngleAtan2Lerp(vector[6], vector[7]);
    a = (s32)((u32)a - object[0x3C / 4]);
    b = (s32)((u32)b - object[0x44 / 4]);
    *first = (float)a;
    *second = (float)b;
}
