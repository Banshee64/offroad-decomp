/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 *gCurRacerParams, *gCurRacerBody;
extern float FloatRecipSafe(float);

/* Publish object +0x6C and +0x10 to globals; return FloatRecipSafe(+0x10 block
 * +0x7C * 13.962634f) scaled by (gCurRacerParams +0x8C) * object +0x2D4. */
float func_8001A1DC(u8 *object)
{
    u8 *linked = *(u8 **)(object + 0x10);
    float scaled = *(float *)(linked + 0x7C) * 13.962634f;
    gCurRacerParams = *(u8 **)(object + 0x6C);
    gCurRacerBody = linked;
    return FloatRecipSafe(scaled) * (*(float *)(gCurRacerParams + 0x8C) * *(float *)(object + 0x2D4));
}
