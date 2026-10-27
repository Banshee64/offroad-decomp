/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile u32 D_800903BC[]; /* controller words, volatile as elsewhere */
extern u32 D_80102334, D_8012C1F0, D_800D5920;
extern u8 D_80094960;
extern void func_80040DC0(void), func_80006C50(void), func_80004160(void), func_800078D4(void);
void func_80030FD0(void)
{
    D_800903BC[0] &= 0xC083;
    D_800903BC[1] &= 0xC083;
    func_80040DC0();
    D_80094960 = 0;
    func_80006C50();
    func_80004160();
    func_800078D4();
    D_8012C1F0 = 0;
    D_800D5920 = D_80102334 & 2;
}
