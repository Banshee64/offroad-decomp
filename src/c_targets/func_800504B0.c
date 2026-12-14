/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

extern void *gAudioVoiceFlags; /* one byte per voice; only cleared */
extern void AudioFillBytes(void *, u8, s32);
extern void alInit(void *, ALSynConfig *);
extern void alLink(ALLink *, ALLink *);
extern void *alHeapDBAlloc(char *, s32, void *, s32, s32);
extern void osCreateMesgQueue(void *, void **, s32);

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

    gAudioDmaMesgs = alHeapDBAlloc(0, 0, synConfig->heap, 1, gAudioMaxDmas * sizeof(AudioIoMesg));
    AudioFillBytes(gAudioDmaMesgs, 0, gAudioMaxDmas * sizeof(AudioIoMesg));
    gAudioDmaMesgBuf = alHeapDBAlloc(0, 0, synConfig->heap, 1, gAudioMaxDmas * sizeof(void *));
    AudioFillBytes(gAudioDmaMesgBuf, 0, gAudioMaxDmas * sizeof(void *));
    osCreateMesgQueue(gAudioDmaQueue, gAudioDmaMesgBuf, gAudioMaxDmas);
    alInit(gAudioManager.globals, synConfig);
}
