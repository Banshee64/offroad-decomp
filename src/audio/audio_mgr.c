/* Audio manager: init, audio task building and sample DMA
 * (0x800501A0-0x80050FB0).
 * One retail object: a pad word follows it. */
/* module: 0x800501A0 0x80050FB0 */
/* ido: 5.3 */
#include "offroad_audio.h"
#include "offroad_synth.h"

extern s32 AudioMsToSamples(s32, f32);
extern void AudioCreateManager(ALSynConfig *, AudioConfig *);
extern void AudioAddSeqPlayer(void);
extern void SynthSetOutputRate(u32);
extern void SynthSetWaveBase(s32);
extern s32 osAiSetFrequency(u32);
extern void *gAudioVoiceFlags; /* one byte per voice; only cleared */
extern void alInit(void *, ALSynConfig *);
extern void alLink(ALLink *, ALLink *);
extern u64 rspbootTextStart[];
extern u64 rspbootTextEnd[];
extern u64 aspMainTextStart[];
extern u64 aspMainDataStart[];
extern char gAudioMaxRspCmdsMsg[];
extern char gAudioDmaPtrNullMsg[];
extern void AudioClearDma(void);
extern void alUnlink(ALLink *);
extern Acmd *alAudioFrame(Acmd *, s32 *, s16 *, s32);
extern u32 osAiGetLength(void);
extern void osAiSetNextBuffer(void *, u32);
extern char gAudioDmaNotDoneMsg[];
extern void SeqExit(s32);
extern void alClose(void *);

/* Fill len bytes at dst with value. */
void AudioFillBytes(u8 *dst, u8 value, s32 len)
{
    while (len--) {
        *dst++ = value;
    }
}

/* Read from ROM and wait for the DMA to finish. */
s32 AudioReadRom(u32 romAddr, void *dst, s32 size)
{
    OSIoMesg io;
    OSMesg msg;

    if (gAudioReady == 0) {
        return 0;
    }
    if (size == 0) {
        return 0;
    }
    osInvalDCache(dst, size);
    osPiStartDma(&io, 1, 0, romAddr, dst, size, &gAudioReadQueue);
    osRecvMesg(&gAudioReadQueue, &msg, 1);
    return size;
}

/* Effect delay in samples, rounded down to a multiple of 8. */
s32 AudioMsToSamples(s32 ms, f32 outputRate)
{
    return (s32)((f32)ms * (outputRate / 1000.0f)) & ~7;
}

/* Start the audio driver from a game audio configuration. */
void AudioInit(AudioConfig *cfg)
{
    ALSynConfig synConfig;
    s32 pad[9]; /* stack padding: retail frame size */
    s32 i;
    s32 j;

    osCreateMesgQueue(&gAudioReadQueue, gAudioReadMesgBuf, 8);
    gAudioOutputIndex = 0;
    gAudioLastOutput = 0;
    SynthSetWaveBase(cfg->waveRom);
    synConfig.maxVVoices = gSynthMaxVoices;
    synConfig.maxPVoices = gSynthMaxVoices;
    synConfig.maxUpdates = gSynthMaxUpdates;
    synConfig.dmaproc = AudioDmaNew;
    synConfig.fxType = cfg->fxType;
    SynthSetOutputRate(cfg->outputRate);
    synConfig.outputRate = osAiSetFrequency(cfg->outputRate);
    synConfig.heap = cfg->heap;
    if (synConfig.fxType == AL_FX_CUSTOM) {
        /* Convert the total length and each section's input and output
           delays from milliseconds to samples. */
        cfg->fxParams[1] = AudioMsToSamples(cfg->fxParams[1], cfg->outputRate);
        for (i = 0, j = 2; i < cfg->fxParams[0]; i++) {
            cfg->fxParams[j] = AudioMsToSamples(cfg->fxParams[j], cfg->outputRate);
            j++;
            cfg->fxParams[j] = AudioMsToSamples(cfg->fxParams[j], cfg->outputRate);
            j += 7;
        }
        synConfig.params = cfg->fxParams;
    }
    AudioCreateManager(&synConfig, cfg);
    AudioAddSeqPlayer();
    SeqInit();
    gAudioReady = 1;
}

/* Audio manager setup: frame sizes, voice, DMA, command and output buffers. */
void AudioCreateManager(ALSynConfig *synConfig, AudioConfig *cfg)
{
    u32 i;
    f32 fsize;

    fsize = (f32)synConfig->outputRate / cfg->framesPerSecond;
    gAudioFrameSamples = fsize;
    if (gAudioFrameSamples < fsize) {
        gAudioFrameSamples++;
    }
    if (gAudioFrameSamples & 0xF) {
        gAudioFrameSamples = (gAudioFrameSamples & ~0xF) + 0x10;
    }
    gAudioMinSamples = gAudioFrameSamples - 16;
    gAudioMaxSamples = gAudioFrameSamples + 16 + gAudioExtraSamples;

    gAudioVoices = alHeapDBAlloc(0, 0, synConfig->heap, 1, gSynthMaxVoices * sizeof(ALVoice));
    AudioFillBytes(gAudioVoices, 0, gSynthMaxVoices * sizeof(ALVoice));
    gAudioVoiceFlags = alHeapDBAlloc(0, 0, synConfig->heap, 1, gSynthMaxVoices);
    AudioFillBytes(gAudioVoiceFlags, 0, gSynthMaxVoices);

    gAudioDmaBuffers = alHeapDBAlloc(0, 0, synConfig->heap, 1, gAudioNumDmaBuffers * sizeof(AudioDmaBuffer));
    AudioFillBytes(gAudioDmaBuffers, 0, gAudioNumDmaBuffers * sizeof(AudioDmaBuffer));
    gAudioDmaBuffers[0].node.prev = 0;
    gAudioDmaBuffers[0].node.next = 0;
    for (i = 0; i < gAudioNumDmaBuffers - 1; i++) {
        alLink((ALLink *)&gAudioDmaBuffers[i + 1], (ALLink *)&gAudioDmaBuffers[i]);
        gAudioDmaBuffers[i].ptr = alHeapDBAlloc(0, 0, synConfig->heap, 1, gAudioDmaBufferSize);
        AudioFillBytes(gAudioDmaBuffers[i].ptr, 0, gAudioDmaBufferSize);
    }
    gAudioDmaBuffers[i].ptr = alHeapDBAlloc(0, 0, synConfig->heap, 1, gAudioDmaBufferSize);
    AudioFillBytes(gAudioDmaBuffers[i].ptr, 0, gAudioDmaBufferSize);

    for (i = 0; i < 2; i++) {
        gAudioManager.cmdLists[i] = alHeapDBAlloc(0, 0, synConfig->heap, 1, cfg->maxCmds * sizeof(Acmd));
        AudioFillBytes(gAudioManager.cmdLists[i], 0, cfg->maxCmds * sizeof(Acmd));
    }
    gAudioMaxCmds = cfg->maxCmds;
    for (i = 0; i < AUDIO_NUM_OUTPUTS; i++) {
        gAudioManager.outputs[i] = alHeapDBAlloc(0, 0, synConfig->heap, 1, sizeof(AudioOutput));
        AudioFillBytes(gAudioManager.outputs[i], 0, sizeof(AudioOutput));
        gAudioManager.outputs[i]->data = alHeapDBAlloc(0, 0, synConfig->heap, 1, gAudioMaxSamples * 4);
        AudioFillBytes(gAudioManager.outputs[i]->data, 0, gAudioMaxSamples * 4);
    }

    gAudioDmaMesgs = alHeapDBAlloc(0, 0, synConfig->heap, 1, gAudioMaxDmas * sizeof(OSIoMesg));
    AudioFillBytes(gAudioDmaMesgs, 0, gAudioMaxDmas * sizeof(OSIoMesg));
    gAudioDmaMesgBuf = alHeapDBAlloc(0, 0, synConfig->heap, 1, gAudioMaxDmas * sizeof(void *));
    AudioFillBytes(gAudioDmaMesgBuf, 0, gAudioMaxDmas * sizeof(void *));
    osCreateMesgQueue(&gAudioDmaQueue, gAudioDmaMesgBuf, gAudioMaxDmas);
    alInit(gAudioManager.globals, synConfig);
}

/* Build the next audio task and swap command lists; null before AudioInit. */
OffroadOSTask *AudioNextTask(void)
{
    OffroadOSTask *task;

    if (gAudioReady == 0) {
        return 0;
    }
    task = AudioBuildTask(gAudioManager.outputs[gAudioOutputIndex]);
    gAudioLastOutput = gAudioManager.outputs[gAudioOutputIndex];
    if (++gAudioOutputIndex == AUDIO_NUM_OUTPUTS) {
        gAudioOutputIndex = 0;
    }
    if (task != 0) {
        gAudioCmdListIndex ^= 1;
    }
    return task;
}

#define M_AUDTASK 2

#define sMaxRspCmds gAudioMaxRspCmdsMsg /* "MAXRSPCMDS" */
#define sDmaPtrNull gAudioDmaPtrNullMsg /* "DMAPTRNULL" */

/* Queue the last output buffer for playback and build the RSP task that fills
 * `output` (the SDK example's __amHandleFrameMsg). */
OffroadOSTask *AudioBuildTask(AudioOutput *output)
{
    s32 pad; /* stack padding: retail frame size */
    s16 *audioPtr;
    Acmd *cmdp;
    s32 cmdLen;
    OffroadOSTask *task;

    AudioClearDma();
    audioPtr = (s16 *)osVirtualToPhysical(output->data);
    if (gAudioLastOutput) {
        osAiSetNextBuffer(gAudioLastOutput->data, gAudioLastOutput->frameSamples << 2);
    }
    output->frameSamples = 16 + (((s32)gAudioFrameSamples - (osAiGetLength() >> 2) + gAudioExtraSamples) & ~0xF);
    if (output->frameSamples < gAudioMinSamples) {
        output->frameSamples = gAudioMinSamples;
    }
    cmdp = alAudioFrame(gAudioManager.cmdLists[gAudioCmdListIndex], &cmdLen, audioPtr, output->frameSamples);
    if (gAudioMaxCmds < cmdLen) {
        AudioReportError(sMaxRspCmds, 0, 0);
    }
    task = &output->task;
    task->type = M_AUDTASK;
    task->flags = 0;
    task->ucodeBoot = rspbootTextStart;
    task->ucodeBootSize = (s32)rspbootTextEnd - (s32)rspbootTextStart;
    task->ucode = aspMainTextStart;
    task->ucodeData = aspMainDataStart;
    task->ucodeDataSize = 0x800;
    task->dataPtr = gAudioManager.cmdLists[gAudioCmdListIndex];
    task->dataSize = (cmdp - gAudioManager.cmdLists[gAudioCmdListIndex]) * sizeof(Acmd);
    task->dramStack = 0;
    task->dramStackSize = 0;
    task->outputBuff = 0;
    task->outputBuffSize = 0;
    task->yieldDataPtr = 0;
    task->yieldDataSize = 0;
    return task;
}

/* __amDMA: return a physical address holding [addr, addr + len). */
s32 AudioDma(s32 addr, s32 len, void *state)
{
    void *foundBuffer;
    s32 delta;
    s32 addrEnd, buffEnd;
    AudioDmaBuffer *dmaPtr, *lastDmaPtr;

    lastDmaPtr = 0;
    dmaPtr = gAudioDmaState.firstUsed;
    addrEnd = addr + len;
    while (dmaPtr) {
        buffEnd = dmaPtr->startAddr + gAudioDmaBufferSize;
        if (dmaPtr->startAddr > addr) {
            break;
        } else if (addrEnd <= buffEnd) {
            dmaPtr->lastFrame = gAudioFrame;
            foundBuffer = dmaPtr->ptr + addr - dmaPtr->startAddr;
            return osVirtualToPhysical(foundBuffer);
        }
        lastDmaPtr = dmaPtr;
        dmaPtr = (AudioDmaBuffer *)dmaPtr->node.next;
    }
    dmaPtr = gAudioDmaState.firstFree;
    if (!dmaPtr) {
        AudioReportError(sDmaPtrNull, 0, 0);
        return osVirtualToPhysical(gAudioDmaState.firstUsed);
    }
    gAudioDmaState.firstFree = (AudioDmaBuffer *)dmaPtr->node.next;
    alUnlink((ALLink *)dmaPtr);
    if (lastDmaPtr) {
        alLink((ALLink *)dmaPtr, (ALLink *)lastDmaPtr);
    } else if (gAudioDmaState.firstUsed) {
        lastDmaPtr = gAudioDmaState.firstUsed;
        gAudioDmaState.firstUsed = dmaPtr;
        dmaPtr->node.next = (ALLink *)lastDmaPtr;
        dmaPtr->node.prev = 0;
        lastDmaPtr->node.prev = (ALLink *)dmaPtr;
    } else {
        gAudioDmaState.firstUsed = dmaPtr;
        dmaPtr->node.next = 0;
        dmaPtr->node.prev = 0;
    }
    foundBuffer = dmaPtr->ptr;
    delta = addr & 1;
    addr -= delta;
    dmaPtr->startAddr = addr;
    dmaPtr->lastFrame = gAudioFrame;
    osPiStartDma(&gAudioDmaMesgs[gAudioNumDmas++], 1, 0, addr, foundBuffer, gAudioDmaBufferSize, &gAudioDmaQueue);
    return osVirtualToPhysical(foundBuffer) + delta;
}

/* __amDmaNew */
ALDMAproc AudioDmaNew(void)
{
    if (!gAudioDmaState.initialized) {
        gAudioDmaState.firstUsed = 0;
        gAudioDmaState.firstFree = gAudioDmaBuffers;
        gAudioDmaState.initialized = 1;
    }
    return (ALDMAproc)AudioDma;
}

#define sDmaNotDone gAudioDmaNotDoneMsg /* "DMANOTDONE" */

/* __clearAudioDMA: retire DMA buffers unused for more than the frame lag. */
void AudioClearDma(void)
{
    u32 i;
    OSMesg iomsg;
    AudioDmaBuffer *dmaPtr, *nextPtr;

    for (i = 0; i < gAudioNumDmas; i++) {
        if (osRecvMesg(&gAudioDmaQueue, &iomsg, 0) == -1) {
            AudioReportError(sDmaNotDone, 0, 0);
        }
    }
    dmaPtr = gAudioDmaState.firstUsed;
    while (dmaPtr) {
        nextPtr = (AudioDmaBuffer *)dmaPtr->node.next;
        if (dmaPtr->lastFrame + gAudioDmaLag < gAudioFrame) {
            if (gAudioDmaState.firstUsed == dmaPtr) {
                gAudioDmaState.firstUsed = (AudioDmaBuffer *)dmaPtr->node.next;
            }
            alUnlink((ALLink *)dmaPtr);
            if (gAudioDmaState.firstFree) {
                alLink((ALLink *)dmaPtr, (ALLink *)gAudioDmaState.firstFree);
            } else {
                gAudioDmaState.firstFree = dmaPtr;
                dmaPtr->node.next = 0;
                dmaPtr->node.prev = 0;
            }
        }
        dmaPtr = nextPtr;
    }
    gAudioNumDmas = 0;
    gAudioFrame++;
}

/* Shut the audio driver down: exit the sequencer (stopping its timer) and
 * close the synthesizer. */
void AudioClose(void)
{
    SeqExit(1);
    alClose(gAudioManager.globals);
}
