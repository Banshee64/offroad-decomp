/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80081838;
extern u8 D_800D5927;
extern s32 func_80047A08(s32, u8);

s32 func_80047458(s32 value)
{
    if (D_80081838 != 0) {
        return func_80047A08(value, D_800D5927);
    }
    return 0;
}
