/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern void CollObjHeightYaw(s32, s32, s32 *, s32, s32, s32);

void CollObjHeightYawEntry(s32 a, s32 b, s32 *record, s32 d, s32 e)
{
    s32 value = record[5];

    gCollNormalOut = d;
    gCollPointOut = e;
    CollObjHeightYaw(a, b, record, d, e, value);
}
