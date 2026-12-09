/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gCurRacerParams,gCurRacerBody;
extern float FloatRecipSafe(float);
float func_8001A0E0(u32 *object,float input)
{
    u32 *owner=(u32 *)object[4];
    u32 *physics=(u32 *)object[27];
    float base=((float *)owner)[31]*13.962634086608887f;
    float value=input*((float *)physics)[35]*((float *)object)[181];
    float result;
    gCurRacerParams=(u32)physics;
    gCurRacerBody=(u32)owner;
    result=FloatRecipSafe(value+base);
    return ((float *)object)[181]*base*result;
}
