/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_800D67F8[], D_8015E5B0, D_8015E5B4, D_80082750;
extern void func_80015160(u32 *), func_80048330(void);

/* Clear the full 512x400 screen rectangle (twice, around the optional
   func_80048330 step) and raise the two done flags. The blit command is
   words 0-1, the four corners words 2-9. */
s32 func_80046C68(void)
{
    D_8015E5B0 = 1;
    D_800D67F8[2] = 0;
    D_800D67F8[3] = 0;
    D_800D67F8[4] = 511;
    D_800D67F8[5] = 0;
    D_800D67F8[6] = 511;
    D_800D67F8[7] = 399;
    D_800D67F8[8] = 0;
    D_800D67F8[9] = 399;
    D_800D67F8[0] = 0;
    D_800D67F8[1] = 0;
    func_80015160(D_800D67F8);
    if (!D_80082750) func_80048330();
    D_800D67F8[2] = 0;
    D_800D67F8[3] = 0;
    D_800D67F8[4] = 511;
    D_800D67F8[5] = 0;
    D_800D67F8[6] = 511;
    D_800D67F8[7] = 399;
    D_800D67F8[8] = 0;
    D_800D67F8[9] = 399;
    D_800D67F8[0] = 0;
    D_800D67F8[1] = 0;
    func_80015160(D_800D67F8);
    D_8015E5B4 = 1;
    return 0;
}
