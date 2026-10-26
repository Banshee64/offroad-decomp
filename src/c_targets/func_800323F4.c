/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u32 flags;
    u8 pad04[0x50];
    s32 progress;
    u8 pad58[756 - 0x58];
} RaceEntry;
extern s32 D_80102210, D_800D5310, D_80101B1C;
extern RaceEntry D_80103BF0[];
s32 func_800323F4(s32 threshold)
{
    s32 i;
    if (D_80102210 == 1) {
        return threshold < D_80103BF0[D_800D5310].progress;
    }
    for (i = 0; i < D_80101B1C; i++) {
        if ((D_80103BF0[i].flags & 1) && threshold < D_80103BF0[i].progress) {
            return 1;
        }
    }
    return 0;
}
