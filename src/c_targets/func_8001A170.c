/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 *D_80095994;
extern u8 *D_8015E630;
extern float func_80042A30(float);

float func_8001A170(u8 *object)
{
    u8 *a = *(u8 **)(object + 0x6C);
    u8 *b = *(u8 **)(object + 0x10);
    float input = *(float *)(a + 0x8C) * *(float *)(object + 0x2D4);
    float scale = *(float *)(b + 0x7C) * 13.962634f;

    D_80095994 = a;
    D_8015E630 = b;
    return scale * func_80042A30(input);
}
