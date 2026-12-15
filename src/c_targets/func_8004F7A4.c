/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_os.h"
/* PAL timer thread (thread 8): on each timer message call gTickCallback, if set. */
void PalTimerThread(void *argument)
{
    (void)argument;
    for (;;) {
        void (*callback)(void);
        osRecvMesg(&gPalTimerQueue, 0, 1);
        callback = gTickCallback;
        if (callback) {
            callback();
        }
    }
}
