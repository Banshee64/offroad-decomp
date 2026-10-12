/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 *D_80095994, *D_8015E630;
extern float func_80042A30(float);

/* Publish object +0x6C and +0x10 to globals; return func_80042A30(+0x10 block
 * +0x7C * 13.962634f) scaled by (D_80095994 +0x8C) * object +0x2D4. */
float func_8001A1DC(u8 *object)
{
    u8 *linked = *(u8 **)(object + 0x10);
    float scaled = *(float *)(linked + 0x7C) * 13.962634f;
    D_80095994 = *(u8 **)(object + 0x6C);
    D_8015E630 = linked;
    return func_80042A30(scaled) * (*(float *)(D_80095994 + 0x8C) * *(float *)(object + 0x2D4));
}
