/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

extern void *AudioDmaNew(void);
extern s32 AudioMsToSamples(s32, f32);
extern void AudioCreateManager(ALSynConfig *, AudioConfig *);
extern void AudioAddSeqPlayer(void);
extern void SeqInit(void);
extern void SynthSetOutputRate(u32);
extern void SynthSetWaveBase(s32);
extern s32 osAiSetFrequency(u32);
extern void osCreateMesgQueue(void *, void **, s32);

/* Start the audio driver from a game audio configuration. */
void AudioInit(AudioConfig *cfg)
{
    ALSynConfig synConfig;
    s32 pad[9]; /* stack padding: retail frame size */
    s32 i;
    s32 j;

    osCreateMesgQueue(gAudioReadQueue, gAudioReadMesgBuf, 8);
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
