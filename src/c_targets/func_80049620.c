/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 pad0[0x14];
    u32 flags;
    u8 pad18[0x1C - 0x18];
    u16 propIndex; /* index into gPropKnockedBits / gPropKnockedAngle */
    u16 kind;
    u8 pad20[0x3C - 0x20];
    u32 angle[3];
    u8 pad48[0x58 - 0x48];
    u32 task;
} KnockableProp;

/* Settle a flagged object: snap or rescale its position words, then clear its pending bits. */
extern u32 gPropKnockedBits[], gPropKnockedAngle[];
extern u32 gObjFlagHasAnim, gPropFallEndClear, gObjFlagHasTask;
extern float AngleSinCosLerp(s32, float *);
extern u32 MathAngleFromFloat(float *);
extern void AnimStop(u32 *); /* u32 * as in the drafts that share host tests */
void PropApplyKnocked(KnockableProp *object)
{
    u32 index = object->propIndex;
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
