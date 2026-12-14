/* kmc-flags: -g */
#include "offroad_types.h"
extern void *volatile gAudioTaskActive;
extern s16 gAudioTaskRunning;
extern volatile u16 gGfxYielded;
extern volatile s32 gGfxListRunning;
extern volatile u32 gGfxLists[][5]; /* {start, ?, length, free, frame parity}; volatile as in VideoInit */
extern u8 gGfxTask[];
extern s32 osSpTaskYielded(void *);
extern void RspStartTask(void *), VideoKick(void);

/* SP task done. After an audio task: clear it and kick the next task. After
   a graphics task: free its list slot unless it only yielded, then start the
   pending audio task, if any, or kick the next task. */
void VideoOnSpDone(void)
{
    if (gAudioTaskActive) {
        if (gAudioTaskRunning) {
            gAudioTaskActive = 0;
            VideoKick();
            return;
        }
        if (!osSpTaskYielded(gGfxTask)) {
            gGfxYielded = 0;
            gGfxLists[gGfxListRunning][3] = 1;
            gGfxListRunning = -1;
        }
        RspStartTask(gAudioTaskActive);
        gAudioTaskRunning = 1;
        return;
    }
    gGfxLists[gGfxListRunning][3] = 1;
    gGfxListRunning = -1;
    VideoKick();
}
