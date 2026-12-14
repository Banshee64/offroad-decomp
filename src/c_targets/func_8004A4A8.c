/* kmc-flags: -g */
/* Pitch and roll of the ground normal in vector[6..8] (atan2 of z and of x
   against y) minus the object's own pitch and roll, as floats. */
#include "offroad_dma_matching.h"
extern s32 AngleAtan2Lerp(float, float);
void ObjGroundTiltAngles(u32 *object, float *vector, float *pitchOut, float *rollOut)
{
    s32 pitchDelta = AngleAtan2Lerp(vector[8], vector[7]);
    s32 rollDelta = AngleAtan2Lerp(vector[6], vector[7]);
    pitchDelta = (s32)((u32)pitchDelta - object[0x3C / 4]);
    rollDelta = (s32)((u32)rollDelta - object[0x44 / 4]);
    *pitchOut = (float)pitchDelta;
    *rollOut = (float)rollDelta;
}
