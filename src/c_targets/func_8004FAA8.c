/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_dma_matching.h"
#include "offroad_audio.h"

extern void * volatile gAudioTaskNew, * volatile gAudioTaskQueued;
/* gFramebuffers is {address, free}[2]: D_800971AC is gFramebuffers[0][1], D_800971B0 is
   gFramebuffers[1][0]. Through the parent array GCC loads [0][0] via a computed
   address (addiu + lw) instead of retail's lui/lw pairs, so the words stay separate. */
extern void * volatile gFramebuffers, * volatile D_800971B0;
extern volatile s32 gFbShown, gFbWaiting, gSoundReady, osTvType;
extern u32 D_800971AC[];
extern void (* volatile gTickCallback)(void);
extern void VideoStartNextTask(void), VideoKick(void);
extern void *osViGetCurrentFramebuffer(void), *AudioNextTask(void);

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
    frame = osViGetCurrentFramebuffer();
    if (frame == gFramebuffers) index = 0;
    else index = frame == D_800971B0 ? 1 : -1;
    if (index != gFbShown) {
        if (gFbShown >= 0) D_800971AC[gFbShown * 2] = 1;
        gFbShown = index;
        gFbWaiting = -1;
        VideoKick();
    }
    if (gSoundReady) gAudioTaskNew = AudioNextTask();
    if (osTvType) {
        void (*callback)(void) = gTickCallback;
        if (callback) callback();
    }
}
