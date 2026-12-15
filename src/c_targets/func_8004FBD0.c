/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"

extern void * volatile gAudioTaskActive, * volatile gAudioTaskQueued;
extern volatile s32 gGfxListRunning, gFbDrawing, gGfxListReady;
extern volatile u16 gGfxYielded;
extern void osSpTaskYield(void *), RspStartTask(void *);
extern void GfxPrepareTask(s32);

/* Video task selector. With no task in flight, launch a queued one (the
   display-list path via osSpTaskYield, otherwise RspStartTask), relaunch
   the graphics task once if gGfxYielded asks for it, or else pick a free
   framebuffer slot for the ready display list, fill in the graphics task
   (GfxPrepareTask) and launch it. */
void VideoStartNextTask(void)
{
    void *task;
    s32 slot;
    s32 i;

    if (gAudioTaskActive) {
        return;
    }
    task = gAudioTaskQueued;
    if (task) {
        slot = gGfxListRunning;
        gAudioTaskActive = task;
        gAudioTaskQueued = 0;
        if (slot >= 0) {
            gGfxYielded = 1;
            gAudioTaskRunning = 0;
            osSpTaskYield(task);
        } else {
            gAudioTaskRunning = 1;
            RspStartTask(task);
        }
        return;
    }
    if (gGfxYielded) {
        gGfxYielded = 0;
        RspStartTask(&gGfxTask);
        return;
    }
    if (gFbDrawing < 0 && gGfxListRunning < 0 && gGfxListReady >= 0) {
        for (i = 0; i < 2; i++) {
            if (gFramebuffers[i].free) {
                gFramebuffers[i].free = 0;
                gGfxListRunning = gGfxListReady;
                gFbDrawing = i;
                gGfxListReady = -1;
                gGfxTask.flags = 0;
                GfxPrepareTask(gGfxListRunning);
                RspStartTask(&gGfxTask);
                return;
            }
        }
    }
}
