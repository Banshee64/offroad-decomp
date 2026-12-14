/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_audio.h"
extern u8 gPalTimerQueue[];
extern void (*gTickCallback)(void);
extern s32 osRecvMesg(void *, void *, s32);
/* PAL timer thread (thread 8): on each timer message call gTickCallback, if set. */
void PalTimerThread(void *argument)
{
    (void)argument;
    for (;;) {
        void (*callback)(void);
        osRecvMesg(gPalTimerQueue, 0, 1);
        callback = gTickCallback;
        if (callback) {
            callback();
        }
    }
}
