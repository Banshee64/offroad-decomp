/* kmc-flags: -g */
#include "offroad_object.h"

/* Settle a flagged object: snap or rescale its position words, then clear its pending bits. */
extern u32 gPropKnockedBits[], gPropKnockedAngle[];
extern u32 gObjFlagHasAnim, gPropFallEndClear, gObjFlagHasTask;
extern float AngleSinCosLerp(s32, float *);
extern u32 MathAngleFromFloat(float *);
extern void AnimStop(u32 *); /* u32 * as in the drafts that share host tests */
void PropApplyKnocked(SceneObject *object)
{
    u32 index = OBJ_KIND_HI(object); /* prop index into gPropKnockedBits / gPropKnockedAngle */
    float first, second;
    float scale;
    u32 bit;
    bit = index & 31;
    if (gPropKnockedBits[index >> 5] & (1 << bit)) {
        if (!(object->flags & 4)) {
            second = AngleSinCosLerp(object->angle[1] - gPropKnockedAngle[index], &first);
            scale = 1073741824.0f;
            first *= scale;
            object->angle[0] -= MathAngleFromFloat(&first);
            second *= scale;
            object->angle[2] -= MathAngleFromFloat(&second);
        } else {
            object->angle[1] = gPropKnockedAngle[index];
            object->angle[0] += 0xC0000000U;
        }
        if (object->flags & gObjFlagHasAnim) AnimStop((u32 *)object);
        object->task = 0;
        object->flags &= ~gPropFallEndClear;
        object->flags &= ~gObjFlagHasTask;
    }
}
