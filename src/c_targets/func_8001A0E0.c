/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_80095994,D_8015E630;
extern float func_80042A30(float);
float func_8001A0E0(u32 *object,float input)
{
    u32 *owner=(u32 *)object[4];
    u32 *physics=(u32 *)object[27];
    float base=((float *)owner)[31]*13.962634086608887f;
    float value=input*((float *)physics)[35]*((float *)object)[181];
    float result;
    D_80095994=(u32)physics;
    D_8015E630=(u32)owner;
    result=func_80042A30(value+base);
    return ((float *)object)[181]*base*result;
}
