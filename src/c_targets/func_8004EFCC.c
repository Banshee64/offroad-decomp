/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile s32 D_80000300;
extern s32 D_800963D8, D_80100138;
extern u32 D_8006D0C4;
extern void *D_80096988;
extern u8 D_80084D40[], D_800851A0[], D_80085600[];
extern u8 D_8008A000[];
extern u32 D_80089880[480];         /* PI manager message buffer */
extern u8 D_80088880[0x1000];       /* idle thread stack, ends at D_80089880 */
extern u8 D_800886C8[];             /* idle thread */
extern void func_8005DB70(s32), func_8005DF00(void *), func_8005E400(s32);
extern void func_8005DF50(u32), func_800609F0(s32, void *, void *, s32);
extern void func_80061F20(void *, s32, void (*)(void *), void *, void *, s32);
extern void func_800628B0(void *), func_8004F0CC(void *);

/* Boot thread: pick the VI mode for the TV type, start the PI manager and
   the idle thread, then spin. */
void func_8004EFCC(void *argument)
{
    void *mode;
    s32 region;
    u32 features;

    func_8005DB70(254);
    region = D_80000300;
    if (region == 1) {
        mode = D_80084D40;
    } else {
        mode = D_800851A0;
        if (region == 2) mode = D_80085600;
    }
    func_8005DF00(mode);
    D_80096988 = mode;
    D_800963D8 = 0;
    func_8005E400(1);
    features = D_8006D0C4;
    D_80100138 = 1;
    func_8005DF50(features);
    func_800609F0(150, D_8008A000, D_80089880, 480);
    func_80061F20(D_800886C8, 2, func_8004F0CC, 0, D_80088880 + 0x1000, 10);
    func_800628B0(D_800886C8);
    for (;;) {
    }
}
