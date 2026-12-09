/* kmc-flags: -g */
#include "offroad_types.h"
extern volatile s32 D_80000300;
extern s32 gViUnblanked, D_80100138;
extern u32 gViSpecialFeatures;
extern void *gViModeCurrent;
extern u8 D_80084D40[], D_800851A0[], gViModeMpal[];
extern u8 gPiCmdQueue[];
extern u32 gPiCmdBuf[480];         /* PI manager message buffer */
extern u8 gMainThreadStack[0x1000];       /* idle thread stack, ends at gPiCmdBuf */
extern u8 gMainThread[];             /* idle thread */
extern void func_8005DB70(s32), func_8005DF00(void *), func_8005E400(s32);
extern void func_8005DF50(u32), func_800609F0(s32, void *, void *, s32);
extern void func_80061F20(void *, s32, void (*)(void *), void *, void *, s32);
extern void func_800628B0(void *), MainThread(void *);

/* Boot thread: pick the VI mode for the TV type, start the PI manager and
   the idle thread, then spin. */
void IdleThread(void *argument)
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
        if (region == 2) mode = gViModeMpal;
    }
    func_8005DF00(mode);
    gViModeCurrent = mode;
    gViUnblanked = 0;
    func_8005E400(1);
    features = gViSpecialFeatures;
    D_80100138 = 1;
    func_8005DF50(features);
    func_800609F0(150, gPiCmdQueue, gPiCmdBuf, 480);
    func_80061F20(gMainThread, 2, MainThread, 0, gMainThreadStack + 0x1000, 10);
    func_800628B0(gMainThread);
    for (;;) {
    }
}
