/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_dma_matching.h"

extern void * volatile gAudioTaskNew, * volatile gAudioTaskQueued;
extern void * volatile gFramebuffers, * volatile D_800971B0;
extern volatile s32 gFbShown, gFbWaiting, gSoundReady, D_80000300;
extern u32 D_800971AC[];
extern void (* volatile gTickCallback)(void);
extern void VideoStartNextTask(void), VideoKick(void);
extern void *func_8005DB30(void), *func_800509CC(void);

void VideoOnRetrace(void)
{
    void *pending = gAudioTaskNew;
    void *frame;
    s32 index;
    if (pending) {
        gAudioTaskQueued = pending;
        gAudioTaskNew = 0;
        VideoStartNextTask();
    }
    frame = func_8005DB30();
    if (frame == gFramebuffers) index = 0;
    else index = frame == D_800971B0 ? 1 : -1;
    if (index != gFbShown) {
        if (gFbShown >= 0) D_800971AC[gFbShown * 2] = 1;
        gFbShown = index;
        gFbWaiting = -1;
        VideoKick();
    }
    if (gSoundReady) gAudioTaskNew = func_800509CC();
    if (D_80000300) {
        void (*callback)(void) = gTickCallback;
        if (callback) callback();
    }
}
