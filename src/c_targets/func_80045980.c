/* kmc-flags: -g */
#include "offroad_types.h"
/* Race-state reset: clears flags, sets the four HUD buffer pointers and the
   two 4-word slot arrays, then picks the course value. */
extern u32 D_800D52D0, D_8009636C, D_80101F88, D_80101F84;
extern u8 D_800959A1, D_800959A0;
extern u8 *D_800928E0;
extern u8 *D_8015E640, *D_8015E644, *D_8015E648, *D_8015E64C;
extern u32 D_80102228[8], D_8012C594, D_800806E8[], D_801001A8;
void func_80045980(void)
{
    s32 i;
    u8 *base = D_800928E0;
    D_800D52D0 = 0;
    D_8009636C = 0;
    D_800959A1 = 0;
    D_800959A0 = 0;
    D_80101F88 = 0;
    D_80101F84 = 0;
    D_8015E640 = base + 0x1e0;
    D_8015E644 = base + 0x240;
    D_8015E648 = base + 0x200;
    D_8015E64C = base + 0x260;
    for (i = 0; i < 4; i++) {
        D_80102228[i] = D_80102228[i + 4] = 0;
        
    }
    D_801001A8 = D_800806E8[D_8012C594];
}
