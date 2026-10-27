/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_8012C594, D_80101B04, D_8012C120, D_800963B8;
extern u32 D_8006D9DC;
extern u32 *D_8006CECC[], *D_8006CEA8[];
extern s32 D_8006CEF0[], D_8006CF14[];
extern u32 func_80048388(u32);

/* Advance the event sequence and add a tier award plus the selector-32 setting. */
void func_80007760(u32 *object, u32 event)
{
    u32 *table;
    u32 bonus;

    if ((object[0] & 9) != 1)
        return;
    table = D_8006CECC[D_8012C594];
    if (event != table[D_80101B04])
        return;
    table = D_8006CEA8[D_8012C594];
    D_80101B04++;
    if (D_80101B04 >= D_8006CEF0[D_8012C594])
        D_80101B04 = 0;
    bonus = func_80048388(32);
    D_800963B8 += table[D_8012C120] + bonus;
    if (D_8012C120 < D_8006CF14[D_8012C594] - 1)
        D_8012C120++;
    D_8006D9DC |= 2;
}
