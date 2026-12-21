/* Boot, threads, video and graphics/audio task startup
 * (0x8004EF70-0x800501A0).
 * One retail object: a pad word follows it. */
/* module: 0x8004EF70 0x800501A0 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80087B58 */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"
#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_race.h"
#include "offroad_names.h"
#include "offroad_dma_matching.h"
#include "offroad_gfx.h"
#include "offroad_sound.h"
#include "offroad_sequencer.h"
#include "offroad_draw.h"

typedef unsigned long long TickCount;

extern void osInitialize(void);
extern void IdleThread(void *);
extern s32 gViUnblanked;
extern s32 gViFeaturesPending; /* write-only: set to 1 before each osViSetSpecialFeatures call, never read */
extern u32 gViSpecialFeatures;
extern void *gViModeCurrent;
extern u8 gMainThreadStack[0x1000];       /* main thread stack, ends at gPiCmdBuf */
extern void osCreateViManager(s32);
extern void osViSetSpecialFeatures(u32);
extern void MainThread(void *);
extern void DmaThread(void *), GameMain(void);
extern volatile s32 gGfxBufferIndex, gGfxListReady, gGfxListRunning, gFbDrawing;
extern s32 gFbUnusedIndex;
extern volatile s32 gFbWaiting, gFbShown;
extern u8 gPalTimerStackTop[];
extern TickCount osClockRate;
extern u8 gFramebufferMem[];
extern u8 gVideoThreadStack[0x1000];
extern void AudioStartup(void), PadSiInit(void);
extern void GfxPlaceListBuffers(s32);
extern void VideoEventThread(void *), PalTimerThread(void *);
extern u8 gTrack0DataEnd[];
extern u8 gTrack1DataEnd[];
extern u8 gTrack2DataEnd[];
extern u8 gTrack3DataEnd[];
extern u8 gTrack4DataEnd[];
extern u8 gTrack5DataEnd[];
extern u8 gTrack6DataEnd[];
extern u8 gTrack7DataEnd[];
extern u8 gTrack8DataEnd[];
extern u8 gMenuDataEnd[];
extern u32 gGfxListSize;
extern void GfxBeginFrame(s32);
extern u32 gGfxFrameWord, gGfxFrameWordCopy; /* gGfxFrameWordCopy = gGfxFrameWord is their only use */
extern u32 gGfxListsSubmitted;
extern void VideoKick(void);
extern void VideoOnSpDone(void);
extern void VideoOnDpDone(void);
extern void VideoOnRetrace(void);
extern void VideoStartNextTask(void);
extern void VideoOnPreNmi(void);
extern void *volatile gAudioTaskActive;
extern volatile u16 gGfxYielded;
extern s32 osSpTaskYielded(void *);
extern void RspStartTask(void *);
extern s32 gViFirstFrame;
extern u32 gViSavedXScale, gViSavedHStart, gViSavedYScale;
extern void osViSwapBuffer(void *);
extern void * volatile gAudioTaskNew, * volatile gAudioTaskQueued;
/* gFramebuffers is Framebuffer[2] ({address, free}): gFramebuffer0Free is gFramebuffers[0].free,
   gFramebuffer1Address is gFramebuffers[1].address. The parent forms also match (struct type), but
   scripts/test_video_scheduler_host.py models these two words separately. */
extern void * volatile gFramebuffer1Address;
extern volatile s32 gSoundReady;
extern u32 gFramebuffer0Free[];
extern void *osViGetCurrentFramebuffer(void), *AudioNextTask(void);
extern void osSpTaskYield(void *);
extern void GfxPrepareTask(s32);
extern s32 gPausePlayer;
extern void osWritebackDCacheAll(void);
extern void osSpTaskLoad(void *);
extern void osSpTaskStartGo(void *);
extern u8 rspbootTextEnd[], rspbootTextStart[];
extern u8 gAudioHeapMem[];  /* its memory */
extern u8 gRomSeqFile[], gRomSeqTable[], gRomWaveData[]; /* ROM addresses */
extern void AudioErrorStub(void); /* empty */
extern void alHeapInit(void *heap, void *base, u32 len);
extern void AudioSetErrorCallback(void (*callback)(void));
extern void AudioInit(AudioConfig *config);
extern u32 SeqGetMemorySize(u32 rom);
extern void SeqOpen(u32 rom, void *memory, u32 len);
extern u32 SeqGetTableSize(SeqPlayer *player, u32 rom);
extern void SeqLoadTable(SeqPlayer *player, u32 rom, s32 keepOpen, void *table, u32 size);
extern void SeqLoadAll(void);
extern u32 SeqGetRangeLoadSize(s32 firstId, s32 count);
extern void SeqLoadRange(s32 firstId, s32 count, void *dst);

/* Boot entry: osInitialize, then create and start the idle thread (thread 1). */
void BootMain(void)
{
    osInitialize();
    osCreateThread(&gIdleThread, 1, IdleThread, 0, &gMainThread, 0); /* the idle stack ends at gMainThread */
    osStartThread(&gIdleThread);
}

/* Idle thread: pick the VI mode for the TV type, start the PI manager and
   the main thread, then spin. */
void IdleThread(void *argument)
{
    void *mode;
    s32 region;
    u32 features;

    osCreateViManager(254);
    region = osTvType;
    if (region == 1) {
        mode = &osViModeNtscLpn1;
    } else {
        mode = &osViModePalLpn1;
        if (region == 2) mode = &osViModeMpalLpn1;
    }
    osViSetMode(mode);
    gViModeCurrent = mode;
    gViUnblanked = 0;
    osViBlack(1);
    features = gViSpecialFeatures;
    gViFeaturesPending = 1;
    osViSetSpecialFeatures(features);
    osCreatePiManager(150, &gPiCmdQueue, gPiCmdBuf, 480);
    osCreateThread(&gMainThread, 2, MainThread, 0, gMainThreadStack + 0x1000, 10);
    osStartThread(&gMainThread);
    for (;;) {
    }
}

/* Main thread (thread 2): create the DMA queue, start the DMA thread and run the game. */
void MainThread(void *argument)
{
    (void)argument;
    osCreateMesgQueue(&gDmaMesgQueue, gDmaMesgs, 1);
    osCreateThread(&gDmaThreadObj, 3, DmaThread, 0, &gViSavedVStart, 50); /* the DMA stack ends at this word */
    osStartThread(&gDmaThreadObj);
    GameMain();
}

/* Per-task ready flags (word 3), also updated by the scheduler thread. */
/* Thread 4's 0x1000-byte stack; its top is thread 8's storage (gPalTimerThread). */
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
    gFbUnusedIndex = -1;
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

#define ALIGN16(p) (((u32)(p) + 15) >> 4)

/* Wait for the current frame, then place the two frame buffers after the
   end of the code/data loaded for `mode` (16-byte aligned) and split the
   space up to gFramebufferMem between them. Each case shifts back by 4; GCC
   merges those shifts at the join, so an unknown mode skips it and keeps
   whatever was in `base` (retail behaviour). */
void GfxPlaceListBuffers(s32 mode)
{
    u32 base;
    u32 size;

    GfxWaitIdle(0);
    switch (mode) {
    case 0:
        base = ALIGN16(gTrack0DataEnd) << 4;
        break;
    case 1:
        base = ALIGN16(gTrack1DataEnd) << 4;
        break;
    case 2:
        base = ALIGN16(gTrack2DataEnd) << 4;
        break;
    case 3:
        base = ALIGN16(gTrack3DataEnd) << 4;
        break;
    case 4:
        base = ALIGN16(gTrack4DataEnd) << 4;
        break;
    case 5:
        base = ALIGN16(gTrack5DataEnd) << 4;
        break;
    case 6:
        base = ALIGN16(gTrack6DataEnd) << 4;
        break;
    case 7:
        base = ALIGN16(gTrack7DataEnd) << 4;
        break;
    case 8:
        base = ALIGN16(gTrack8DataEnd) << 4;
        break;
    case 9:
        base = ALIGN16(gMenuDataEnd) << 4;
        break;
    }
    size = ((u32)gFramebufferMem - base) & ~0x1F;
    size >>= 1;
    gGfxLists[0].start = base;
    gGfxLists[1].start = base + size;
    gGfxListSize = size;
    if (gNumPlayers == 2) {
        GfxBeginFrame(1);
    } else {
        GfxBeginFrame(0);
    }
}

/* Empty hook; the context-switch routines call it before restoring a task. */
void TaskPreRestoreHook(void) {
}

/* Empty hook; the context-switch routines call it after restoring sp, fp and gp. */
void TaskPostRestoreHook(void) {
}

/* Start a frame's display list: claim the first free list buffer if none is selected (-1 if none is free), record the frame parity and point gDisplayListHead at the buffer. The gotos keep retail's block order (selected-buffer block before the search loop); if/loop forms put the search first. */
s32 GfxBeginList(void)
{
    s32 index=0;
    if(gGfxBufferIndex<0)goto search;
    goto selected;
found:
    gGfxLists[index].free=0;
    gGfxBufferIndex=index;
selected:
    {
        u32 first=gGfxBufferIndex,second=gGfxBufferIndex;
        u32 buffer;
        gGfxFrameWordCopy=gGfxFrameWord;
        buffer=gGfxLists[first].start;
        gGfxLists[second].parity=gFrameParity;
        gDisplayListHead=(Gfx *)buffer;
        return 0;
    }
search:
    do {
        if(gGfxLists[index].free)goto found;
        index++;
    }while(index<2);
    return -1;
}

/* Close the frame's display list and record its length for the current slot. */
void GfxEndList(void)
{
    u32 length;

    gGfxListsSubmitted++;
    gDPFullSync(gDisplayListHead++);
    gSPEndDisplayList(gDisplayListHead++);
    length = (u32)(unsigned long)gDisplayListHead - gGfxLists[gGfxBufferIndex].start;
    gGfxLists[gGfxBufferIndex].length = length;
    gGfxListReady = gGfxBufferIndex;
    gGfxBufferIndex = -1;
    VideoKick();
}

/* Spin until no framebuffer is being drawn or waiting (both indices negative). */
s32 GfxWaitIdle(s32 unused) /* callers pass 0 */
{
    while (gFbDrawing >= 0 || gFbWaiting >= 0) {
    }
    return 0;
}

/* Thread entry (started by VideoInit): block on the message queue at
   gVideoQueue and run the handler for each request code 1..5. */
void VideoEventThread(void *arg)
{
    OSMesg msg;

    for (;;) {
        osRecvMesg(&gVideoQueue, &msg, 1);
        switch ((s32)msg) {
        case 1:
            VideoOnSpDone();
            break;
        case 2:
            VideoOnDpDone();
            break;
        case 3:
            VideoOnRetrace();
            break;
        case 4:
            VideoStartNextTask();
            break;
        case 5:
            VideoOnPreNmi();
            break;
        }
    }
}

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
        if (!osSpTaskYielded(&gGfxTask)) {
            gGfxYielded = 0;
            gGfxLists[gGfxListRunning].free = 1;
            gGfxListRunning = -1;
        }
        RspStartTask(gAudioTaskActive);
        gAudioTaskRunning = 1;
        return;
    }
    gGfxLists[gGfxListRunning].free = 1;
    gGfxListRunning = -1;
    VideoKick();
}

/* DP done: the framebuffer just drawn becomes the waiting one. On the first
   frame also set the VI special features, save the mode's xScale/hStart (and
   PAL yScale/vStart), switch to the game's values and unblank the screen. Then
   swap to that framebuffer and kick the next task. */
void VideoOnDpDone(void)
{
    s32 framebuffer = gFbDrawing;

    gFbDrawing = -1;
    gFbWaiting = framebuffer;
    if (gViFirstFrame) {
        gViFeaturesPending = 1;
        osViSetSpecialFeatures(gViSpecialFeatures);
        gViFirstFrame = 0;
        if (osTvType == 1) {
            u32 *word = &osViModeNtscLpn1.comRegs.xScale;
            u32 xScale = *word;
            u32 hStart = osViModeNtscLpn1.comRegs.hStart;
            *word = 0x21A;
            gViSavedHStart = hStart;
            gViSavedXScale = xScale;
            osViModeNtscLpn1.comRegs.hStart = hStart + 0xFFFF0;
        } else if (osTvType == 2) {
            u32 *word = &osViModeMpalLpn1.comRegs.xScale;
            u32 xScale = *word;
            u32 hStart = osViModeMpalLpn1.comRegs.hStart;
            *word = 0x21A;
            gViSavedHStart = hStart;
            gViSavedXScale = xScale;
            osViModeMpalLpn1.comRegs.hStart = hStart + 0xFFFF0;
        } else {
            u32 *word = &osViModePalLpn1.comRegs.xScale;
            u32 xScale = *word;
            u32 hStart = osViModePalLpn1.comRegs.hStart;
            u32 yScale = osViModePalLpn1.fldRegs[0].yScale;
            u32 vStart = osViModePalLpn1.fldRegs[0].vStart;
            gViSavedXScale = xScale;
            *word = 0x21A;
            gViSavedHStart = hStart;
            gViSavedYScale = yScale;
            osViModePalLpn1.fldRegs[0].yScale = 0x358;
            gViSavedVStart = vStart;
            osViModePalLpn1.comRegs.hStart = hStart + 0xFFFF0;
            osViModePalLpn1.fldRegs[0].vStart = 0x320258;
        }
        gViUnblanked = 1;
        osViBlack(0);
    }
    osViSwapBuffer((void *)gFramebuffers[framebuffer].address);
    VideoKick();
}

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
    else index = frame == gFramebuffer1Address ? 1 : -1;
    if (index != gFbShown) {
        if (gFbShown >= 0) gFramebuffer0Free[gFbShown * 2] = 1;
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

/* Set the callback the retrace (or PAL timer) handler calls each tick. */
void VideoSetTickCallback(void (*callback)(void)) {
    gTickCallback = callback;
}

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

/* Copy the TV-type-specific display words for NTSC (1), MPAL (2) or PAL, then reset and restart the boot-time subsystems. */
void VideoOnPreNmi(void)
{
    if (osTvType == 1) {
        osViModeNtscLpn1.comRegs.xScale = gViSavedXScale;
        osViModeNtscLpn1.comRegs.hStart = gViSavedHStart;
    } else if (osTvType == 2) {
        osViModeMpalLpn1.comRegs.xScale = gViSavedXScale;
        osViModeMpalLpn1.comRegs.hStart = gViSavedHStart;
    } else {
        osViModePalLpn1.comRegs.xScale = gViSavedXScale;
        osViModePalLpn1.comRegs.hStart = gViSavedHStart;
        osViModePalLpn1.fldRegs[0].yScale = gViSavedYScale;
        osViModePalLpn1.fldRegs[0].vStart = gViSavedVStart;
    }
    gViUnblanked = 0;
    osViBlack(1);
    gPausePlayer = -1;
    gDmaStopped = 1;
    SeqStopAll();
    RumbleStop(0);
    RumbleStop(0);
    RumbleStop(1);
    RumbleStop(1);
    gRumblePresent[0] = 0;
    gRumblePresent[1] = 0;
}

/* Ask VideoEventThread to start the next task (message 4). */
void VideoKick(void)
{
    osSendMesg(&gVideoQueue, (OSMesg)4, 1);
}

/* Write back the data cache, then load and start an RSP task. */
void RspStartTask(void *task)
{
    osWritebackDCacheAll();
    osSpTaskLoad(task);
    osSpTaskStartGo(task);
}

/* gSPSegment: G_MOVEWORD (0xBC) to G_MW_SEGMENT (6) at offset segment * 4. */
#define SEGMENT_COMMAND(pkt, segment, base)                                  \
    {                                                                        \
        DrawGfxCmd *_g = (pkt);                                              \
        _g->w0 = 0xBC000006 | ((segment) * 4 << 8);                          \
        _g->w1 = (base);                                                     \
    }

/* Point segments 1 and 2 at the current and the other gFramebuffers buffer
   (G_MOVEWORD/G_MW_SEGMENT), then fill in the graphics task for the given
   slot's display list. */
void GfxPrepareTask(s32 index)
{
    DrawGfxCmd *commands = (DrawGfxCmd *)(unsigned long)gGfxLists[index].start;

    SEGMENT_COMMAND(commands++, 1, gFramebuffers[gFbDrawing].address - 0x80000000U);
    SEGMENT_COMMAND(commands++, 2, gFramebuffers[gFbDrawing ^ 1].address - 0x80000000U);
    gGfxTask.ucodeBootSize = rspbootTextEnd - rspbootTextStart;
    gGfxTask.dataPtr = (void *)(unsigned long)gGfxLists[index].start;
    gGfxTask.dataSize = gGfxLists[index].length;
    gGfxTask.outputBuffSize = (void *)&gDmaCurrent; /* the output buffer ends at gDmaCurrent */
}

void AudioErrorStub(void) {}

/* The callee takes four arguments; retail passes the size as a fifth. */
/* Start the audio system: set up the heap and audio manager, then load the
   instruments, the sequence table and every sequence. */
void AudioStartup(void)
{
    AudioConfig config;
    SeqConfig unused; /* gives retail's stack frame; the limits stay at their defaults */
    u32 size;
    u32 tableSize;
    void *buffer;

    alHeapInit(&gAudioHeap, gAudioHeapMem, 0x38400);
    {
        typedef void (*Callback)(void);
        Callback callback;
        callback = AudioErrorStub;
        AudioSetErrorCallback(callback);
    }
    if (osTvType == 0) config.framesPerSecond = 50.0f;
    else config.framesPerSecond = 60.0f;
    config.outputRate = 22050;
    config.maxCmds = 0x1000;
    config.heap = &gAudioHeap;
    config.waveRom = (u32)(unsigned long)gRomWaveData;
    config.fxType = 0;
    config.fxParams = 0;
    AudioInit(&config);
    SeqSetEffectVolume(0);
    SeqSetMusicVolume(0);
    size = SeqGetMemorySize((u32)(unsigned long)gRomSeqFile);
    buffer = alHeapDBAlloc(0, 0, &gAudioHeap, 1, size);
    SeqOpen((u32)(unsigned long)gRomSeqFile, buffer, size);
    tableSize = SeqGetTableSize(SeqGetPlayer(), (u32)(unsigned long)gRomSeqTable);
    buffer = alHeapDBAlloc(0, 0, &gAudioHeap, 1, tableSize);
    SeqLoadTable(SeqGetPlayer(), (u32)(unsigned long)gRomSeqTable, 0, buffer, tableSize);
    SeqStopAll();
    SeqLoadAll();
}

/* Load every sequence, then let the game start sounds. */
void SeqLoadAll(void)
{
    u32 size = SeqGetRangeLoadSize(0, SeqGetNumSequences());
    void *memory = alHeapDBAlloc(0, 0, &gAudioHeap, 1, size);

    SeqLoadRange(0, SeqGetNumSequences(), memory);
    gSoundReady = 1;
}
