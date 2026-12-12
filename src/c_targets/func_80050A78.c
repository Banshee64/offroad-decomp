/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

typedef unsigned long long u64;
typedef s32 (*ALDMAproc)(s32, s32, void *);

#define M_AUDTASK 2

extern u64 rspbootTextStart[];
extern u64 rspbootTextEnd[];
extern u64 aspMainTextStart[];
extern u64 aspMainDataStart[];
extern char gAudioMaxRspCmdsMsg[];
extern char gAudioDmaPtrNullMsg[];
extern void AudioClearDma(void);
extern void AudioReportError(char *, s32, s32);
extern void alLink(ALLink *, ALLink *);
extern void alUnlink(ALLink *);
extern Acmd *alAudioFrame(Acmd *, s32 *, s16 *, s32);
extern u32 osAiGetLength(void);
extern void osAiSetNextBuffer(void *, u32);
extern s32 osPiStartDma(void *, s32, s32, u32, void *, u32, void *);
extern s32 osVirtualToPhysical(void *);

#define sMaxRspCmds gAudioMaxRspCmdsMsg /* "MAXRSPCMDS" */
#define sDmaPtrNull gAudioDmaPtrNullMsg /* "DMAPTRNULL" */

/* Queue the last output buffer for playback and build the RSP task that fills
 * `output` (the SDK example's __amHandleFrameMsg). */
OffroadOSTask *AudioBuildTask(AudioOutput *output)
{
    s32 pad;
    s16 *audioPtr;
    Acmd *cmdp;
    s32 cmdLen;
    OffroadOSTask *t;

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
    t = &output->task;
    t->type = M_AUDTASK;
    t->flags = 0;
    t->ucodeBoot = rspbootTextStart;
    t->ucodeBootSize = (s32)rspbootTextEnd - (s32)rspbootTextStart;
    t->ucode = aspMainTextStart;
    t->ucodeData = aspMainDataStart;
    t->ucodeDataSize = 0x800;
    t->dataPtr = gAudioManager.cmdLists[gAudioCmdListIndex];
    t->dataSize = (cmdp - gAudioManager.cmdLists[gAudioCmdListIndex]) * sizeof(Acmd);
    t->dramStack = 0;
    t->dramStackSize = 0;
    t->outputBuff = 0;
    t->outputBuffSize = 0;
    t->yieldDataPtr = 0;
    t->yieldDataSize = 0;
    return t;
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
    osPiStartDma(&gAudioDmaMesgs[gAudioNumDmas++], 1, 0, addr, foundBuffer, gAudioDmaBufferSize, gAudioDmaQueue);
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
