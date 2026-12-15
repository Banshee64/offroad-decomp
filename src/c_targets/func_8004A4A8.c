/* kmc-flags: -g */
/* Pitch and roll of the ground normal held in the context's vel (atan2 of z
   and of x against y) minus the object's own pitch and roll, as floats. */
#include "offroad_object.h"
#include "offroad_draw.h"
void ObjGroundTiltAngles(SceneObject *object, SceneTask *ctx, float *pitchOut, float *rollOut)
{
    s32 pitchDelta = AngleAtan2Lerp(ctx->vel[2], ctx->vel[1]);
    s32 rollDelta = AngleAtan2Lerp(ctx->vel[0], ctx->vel[1]);
    pitchDelta = (s32)((u32)pitchDelta - (u32)object->angle[0]);
    rollDelta = (s32)((u32)rollDelta - (u32)object->angle[2]);
    *pitchOut = (float)pitchDelta;
    *rollOut = (float)rollDelta;
}
