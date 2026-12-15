/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_os.h"
typedef unsigned long long TickCount;
/* Per-task ready flags (word 3), also updated by the scheduler thread. */
extern volatile s32 gGfxBufferIndex, gGfxListReady, gGfxListRunning, gFbDrawing;
extern s32 D_800970A8;
extern volatile s32 gFbWaiting, gFbShown;
extern u8 gPalTimerStackTop[];
extern TickCount osClockRate;
extern u8 gFramebufferMem[];
/* Thread 4's 0x1000-byte stack; its top is thread 8's storage (gPalTimerThread). */
extern u8 gVideoThreadStack[0x1000];
extern void AudioStartup(void), PadSiInit(void);
extern void GfxPlaceListBuffers(s32);
extern void VideoEventThread(void *), PalTimerThread(void *);

/* Video/scheduler start-up: mark both tasks ready, set up the two
   framebuffers (0x25800 bytes apart from gFramebufferMem), reset the selection
   state to -1, then create the message queues and start thread 4; when
   osTvType (osTvType) is 0 also set a timer and start thread 8. */
void VideoInit(void)
{
    s32 i;

    AudioStartup();
    for (i = 0; i < 2; i++) {
        gGfxLists[i].free = 1;
    }
    for (i = 0; i < 2; i++) {
        gFramebuffers[i].address = (u32)(unsigned long)(gFramebufferMem + i * 0x25800);
        gFramebuffers[i].free = 1;
    }
    gGfxBufferIndex = -1;
    gGfxListReady = -1;
    gGfxListRunning = -1;
    gFbDrawing = -1;
    D_800970A8 = -1;
    gFbWaiting = -1;
    gFbShown = -1;
    GfxPlaceListBuffers(9);
    PadSiInit();
    osCreateMesgQueue(&gVideoQueue, gVideoMesgs, 32);
    osSetEventMesg(14, &gVideoQueue, (OSMesg)5);
    osSetEventMesg(4, &gVideoQueue, (OSMesg)1);
    osSetEventMesg(9, &gVideoQueue, (OSMesg)2);
    osViSetEvent(&gVideoQueue, (OSMesg)3, 1);
    osCreateThread(&gVideoThread, 4, VideoEventThread, 0, gVideoThreadStack + sizeof(gVideoThreadStack), 90);
    osStartThread(&gVideoThread);
    if (osTvType == 0) {
        osCreateMesgQueue(&gPalTimerQueue, gPalTimerMesgs, 2);
        osSetTimer(&gPalTimer, 0, osClockRate * 16666 / 1000000,
                     &gPalTimerQueue, 0);
        osCreateThread(&gPalTimerThread, 8, PalTimerThread, 0, gPalTimerStackTop, 85);
        osStartThread(&gPalTimerThread);
    }
}
