/* Two projected angles relative to the object's stored orientation. */
#include "offroad_dma_matching.h"
extern s32 func_80042868(float, float);
void func_8004A4A8(u32 *object, float *vector, float *first, float *second)
{
    s32 a = func_80042868(vector[8], vector[7]);
    s32 b = func_80042868(vector[6], vector[7]);
    a = (s32)((u32)a - object[0x3C / 4]);
    b = (s32)((u32)b - object[0x44 / 4]);
    *first = (float)a;
    *second = (float)b;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
