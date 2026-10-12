/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_800962F8, D_800962FC, D_80096300, D_800CF614, D_80103A1C;

/* Clear five state words. */
void func_800078D4(void)
{
    D_800962F8 = 0;
    D_800962FC = 0;
    D_80096300 = 0;
    D_800CF614 = 0;
    D_80103A1C = 0;
}
