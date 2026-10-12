/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80081838;
extern u8 D_80096A43;
extern s32 func_80047A08(s32, u8);

s32 func_80047494(s32 value)
{
    if (D_80081838 != 0) {
        return func_80047A08(value, D_80096A43);
    }
    return 0;
}
