/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80081840;
extern u8 D_800971DF;
extern s32 func_80047A08(s32, u8);

s32 func_800476BC(s32 value)
{
    if (D_80081840 != 0) {
        return func_80047A08(value, D_800971DF);
    }
    return 0;
}
