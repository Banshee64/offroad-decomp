/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 D_800CF5F0[];
extern void (*gTickCallback)(void);
extern s32 func_800623F0(void *, void *, s32);
void PalTimerThread(void *argument)
{
    (void)argument;
    for (;;) {
        void (*callback)(void);
        func_800623F0(D_800CF5F0, 0, 1);
        callback = gTickCallback;
        if (callback) {
            callback();
        }
    }
}
