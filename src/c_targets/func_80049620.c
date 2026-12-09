/* kmc-flags: -g */
#include "offroad_types.h"
/* Settle a flagged object: snap or rescale its position words, then clear its pending bits. */
extern u32 gPropKnockedBits[], gPropKnockedAngle[];
extern u32 gObjFlagHasAnim, gPropFallEndClear, gObjFlagHasTask;
extern float AngleSinCosLerp(s32, float *);
extern u32 MathAngleFromFloat(float *);
extern void AnimStop(u32 *);
void PropApplyKnocked(u32 *object)
{
    u32 index = ((u16 *)object)[14];
    float first, second;
    float scale;
    u32 bit;
    bit = index & 31;
    if (gPropKnockedBits[index >> 5] & (1 << bit)) {
        if (!(object[5] & 4)) {
            second = AngleSinCosLerp(object[16] - gPropKnockedAngle[index], &first);
            scale = 1073741824.0f;
            first *= scale;
            object[15] -= MathAngleFromFloat(&first);
            second *= scale;
            object[17] -= MathAngleFromFloat(&second);
        } else {
            object[16] = gPropKnockedAngle[index];
            object[15] += 0xC0000000U;
        }
        if (object[5] & gObjFlagHasAnim) AnimStop(object);
        object[22] = 0;
        object[5] &= ~gPropFallEndClear;
        object[5] &= ~gObjFlagHasTask;
    }
}
