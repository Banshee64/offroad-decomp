/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u8 D_80094960;
extern s32 D_800D52D8[];
extern void func_8004CE2C(void);
extern void func_80043FF0(void);

void func_8004CDD0(void)
{
    D_80094960 = (D_80094960 & 0xF1) | 2;
    D_800D52D8[D_80106000[5]] = 0;
    func_8004CE2C();
    func_80043FF0();
}
