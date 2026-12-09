/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gPalTimerQueue[];
extern void (*gTickCallback)(void);
extern s32 func_800623F0(void *, void *, s32);
void PalTimerThread(void *argument)
{
    (void)argument;
    for (;;) {
        void (*callback)(void);
        func_800623F0(gPalTimerQueue, 0, 1);
        callback = gTickCallback;
        if (callback) {
            callback();
        }
    }
}
