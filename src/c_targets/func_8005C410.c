#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern void *alHeapDBAlloc(void *, int, void *, int, int);
extern void alSaveNew(ALSave *);
extern void alAuxBusNew(ALAuxBus *, void *, int);
extern void alMainBusNew(ALMainBus *, void *, int);
extern void *alSynAllocFX(ALSynth *, short, ALSynConfig *, void *);
extern int alMainBusParam(void *, int, void *);
extern void alLink(ALLink *, ALLink *);
extern void alLoadNew(ALLoadFilter *, ALDMANew, void *);
extern int alLoadParam(void *, int, void *);
extern void alResampleNew(ALResampler *, void *);
extern int alResampleParam(void *, int, void *);
extern void alEnvmixerNew(ALEnvMixer *, void *);
extern int alEnvmixerParam(void *, int, void *);
extern int alAuxBusParam(void *, int, void *);
extern int alSaveParam(void *, int, void *);

/* alSynNew: assemble the output chain, physical voices and update pool.
 * The former 8005C570 label is an internal branch join, not a function. */
void alSynNew(ALSynth *driver, ALSynConfig *config)
{
    int i;
    PVoice *voice, *voices;
    void *heap = config->heap;
    void *save, *sources;
    ALParam *params, *param;

    driver->head = 0;
    driver->numPVoices = config->maxPVoices;
    driver->curSamples = 0;
    driver->paramSamples = 0;
    driver->outputRate = config->outputRate;
    driver->maxOutSamples = 160;
    driver->dma = (ALDMANew)config->dmaproc;
    save = alHeapDBAlloc(0, 0, heap, 1, sizeof(ALSave));
    alSaveNew(save);
    driver->outputFilter = save;
    driver->auxBus = alHeapDBAlloc(0, 0, heap, 1, sizeof(ALAuxBus));
    driver->maxAuxBusses = 1;
    sources = alHeapDBAlloc(0, 0, heap, config->maxPVoices, sizeof(void *));
    alAuxBusNew(driver->auxBus, sources, config->maxPVoices);
    driver->mainBus = alHeapDBAlloc(0, 0, heap, 1, sizeof(ALMainBus));
    sources = alHeapDBAlloc(0, 0, heap, config->maxPVoices, sizeof(void *));
    alMainBusNew(driver->mainBus, sources, config->maxPVoices);
    if (config->fxType != AL_FX_NONE)
        alSynAllocFX(driver, 0, config, heap);
    else
        alMainBusParam(driver->mainBus, AL_FILTER_ADD_SOURCE, driver->auxBus);
    driver->pFreeList.next = 0;
    driver->pFreeList.prev = 0;
    driver->pLameList.next = 0;
    driver->pLameList.prev = 0;
    driver->pAllocList.next = 0;
    driver->pAllocList.prev = 0;
    voices = alHeapDBAlloc(0, 0, heap, config->maxPVoices, sizeof(PVoice));
    for (i = 0; i < config->maxPVoices; i++) {
        voice = &voices[i];
        alLink(&voice->node, &driver->pFreeList);
        voice->vvoice = 0;
        alLoadNew(&voice->decoder, driver->dma, heap);
        alLoadParam(&voice->decoder, AL_FILTER_SET_SOURCE, 0);
        alResampleNew(&voice->resampler, heap);
        alResampleParam(&voice->resampler, AL_FILTER_SET_SOURCE, &voice->decoder);
        alEnvmixerNew(&voice->envmixer, heap);
        alEnvmixerParam(&voice->envmixer, AL_FILTER_SET_SOURCE, &voice->resampler);
        alAuxBusParam(driver->auxBus, AL_FILTER_ADD_SOURCE, &voice->envmixer);
        voice->channelKnob = &voice->envmixer.filter;
    }
    alSaveParam(save, AL_FILTER_SET_SOURCE, driver->mainBus);
    params = alHeapDBAlloc(0, 0, heap, config->maxUpdates, sizeof(ALParam));
    driver->paramList = 0;
    for (i = 0; i < config->maxUpdates; i++) {
        param = &params[i];
        param->next = driver->paramList;
        driver->paramList = param;
    }
    driver->heap = heap;
}
