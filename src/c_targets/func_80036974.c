/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_800907EC;
extern s32 D_8012C594;
extern s32 D_80105D84;
extern s32 D_80082734;
extern s32 func_80048388(s32);
extern void func_800078A4(s32);
extern void func_800078D4(void);
extern void func_80048410(s32);
extern void func_800346F4(void);
extern void func_80036A54(void);
extern void func_80043E28(void (*callback)(void), u32 mask);
extern void func_80043EBC(u32 callback, s32 delay);

void func_80036974(void)
{
    func_800078A4(D_800907EC + func_80048388(31));
    func_800078D4();
    func_80048410(D_8012C594 * 4 + 180);
    if (D_80105D84 != 0) {
        s32 value = func_80048388(41);

        if ((D_80082734 == 0) && (value != 0)) {
            if (!(D_80105D84 < value)) {
                func_80043E28(func_800346F4, 0x1800);
            }
        }
    } else if (D_80082734 == 0 && func_80048388(29) != 0) {
        func_80043E28(func_800346F4, 0x1800);
    }
    func_80043EBC((u32)func_80036A54, 0);
}
