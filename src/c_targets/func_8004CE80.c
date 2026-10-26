/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8010227C[], D_801067C4[], D_8007F974;
extern u32 *D_80105F18[];
extern void func_80043FBC(s32, s32), func_80043FF0(void);
void func_8004CE80(u32 index)
{
    do {
        func_80043FBC(0, 1);
        if (D_8010227C[index]) goto done;
    } while (D_801067C4[index]);
    D_80105F18[index][5] |= D_8007F974;
done:
    func_80043FF0();
}
