/* kmc-flags: -g */
#include "offroad_types.h"
extern void *volatile D_800849FC;
extern s16 D_800904B8;
extern volatile u16 D_80094A64;
extern volatile s32 D_800963A8;
extern u32 D_80105EBC[];
extern u8 D_80084A08[];
extern s32 func_8005DAE0(void *);
extern void func_8004FE8C(void *), func_8004FE60(void);

void func_8004F7F0(void)
{
    if (D_800849FC) {
        if (D_800904B8) {
            D_800849FC = 0;
            func_8004FE60();
            return;
        }
        if (!func_8005DAE0(D_80084A08)) {
            D_80094A64 = 0;
            *(u32 *)((u8 *)D_80105EBC + D_800963A8 * 20) = 1;
            D_800963A8 = -1;
        }
        func_8004FE8C(D_800849FC);
        D_800904B8 = 1;
        return;
    }
    *(u32 *)((u8 *)D_80105EBC + D_800963A8 * 20) = 1;
    D_800963A8 = -1;
    func_8004FE60();
}
