/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
extern s32 gViUnblanked;
extern s32 D_80100138; /* write-only: set to 1 before each osViSetSpecialFeatures call, never read */
extern u32 gViSpecialFeatures;
extern void *gViModeCurrent;
extern u8 gMainThreadStack[0x1000];       /* main thread stack, ends at gPiCmdBuf */
extern void osCreateViManager(s32);
extern void osViSetSpecialFeatures(u32);
extern void MainThread(void *);

/* Idle thread: pick the VI mode for the TV type, start the PI manager and
   the main thread, then spin. */
void IdleThread(void *argument)
{
    void *mode;
    s32 region;
    u32 features;

    osCreateViManager(254);
    region = osTvType;
    if (region == 1) {
        mode = &osViModeNtscLpn1;
    } else {
        mode = &osViModePalLpn1;
        if (region == 2) mode = &osViModeMpalLpn1;
    }
    osViSetMode(mode);
    gViModeCurrent = mode;
    gViUnblanked = 0;
    osViBlack(1);
    features = gViSpecialFeatures;
    D_80100138 = 1;
    osViSetSpecialFeatures(features);
    osCreatePiManager(150, &gPiCmdQueue, gPiCmdBuf, 480);
    osCreateThread(&gMainThread, 2, MainThread, 0, gMainThreadStack + 0x1000, 10);
    osStartThread(&gMainThread);
    for (;;) {
    }
}
