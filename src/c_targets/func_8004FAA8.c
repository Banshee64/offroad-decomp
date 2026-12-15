/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_dma_matching.h"
#include "offroad_audio.h"

extern void * volatile gAudioTaskNew, * volatile gAudioTaskQueued;
/* gFramebuffers is Framebuffer[2] ({address, free}): D_800971AC is gFramebuffers[0].free,
   D_800971B0 is gFramebuffers[1].address. The parent forms also match (struct type), but
   scripts/test_video_scheduler_host.py models these two words separately. */
extern void * volatile D_800971B0;
extern volatile s32 gFbShown, gFbWaiting, gSoundReady;
extern u32 D_800971AC[];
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
    if (frame == (void *)gFramebuffers[0].address) index = 0;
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
