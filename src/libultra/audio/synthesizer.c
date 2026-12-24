/* libaudio: alSynNew, alAudioFrame, __allocParam, __freeParam, _collectPVoices, _freePVoice, _timeToSamplesNoRound, _timeToSamples, __nextSampleTime. One retail object (synthesizer.o in the SDK archive). */
/* module: 0x8005C410 0x8005CAA0 */
#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_audio.h"
#include "offroad_os.h"

extern void alSaveNew(ALSave *);
extern void alAuxBusNew(ALAuxBus *, void *, int);
extern void alMainBusNew(ALMainBus *, void *, int);
extern void alLink(ALLink *, ALLink *);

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

extern int __nextSampleTime(ALSynth *, ALPlayer **);
extern int _timeToSamplesNoRound(ALSynth *, int);
extern void _collectPVoices(ALSynth *);

/* alAudioFrame: run due clients, then emit stereo audio in bounded chunks.
 * The former 8005C858 label is this routine's shared epilogue. */
Acmd *alAudioFrame(Acmd *commands, int *count, short *buffer, int samples)
{
    ALPlayer *client;
    ALFilter *output;
    ALSynth *driver = &alGlobals->drvr;
    short temporary = 0;
    Acmd *end = commands;
    Acmd *cursor;
    int chunk;
    short *destination = buffer;

    if (driver->head == 0) {
        *count = 0;
        return commands;
    }
    for (driver->paramSamples = __nextSampleTime(driver, &client);
         driver->paramSamples - driver->curSamples < samples;
         driver->paramSamples = __nextSampleTime(driver, &client)) {
        driver->paramSamples &= ~15;
        client->samplesLeft += _timeToSamplesNoRound(driver, client->handler(client));
    }
    driver->paramSamples &= ~15;
    while (samples > 0) {
        chunk = driver->maxOutSamples < samples ? driver->maxOutSamples : samples;
        cursor = end;
        aSegment(cursor++, 0, 0);
        output = driver->outputFilter;
        output->setParam(output, AL_FILTER_SET_DRAM, destination);
        end = output->handler(output, &temporary, chunk, driver->curSamples, cursor);
        samples -= chunk;
        destination += chunk << 1;
        driver->curSamples += chunk;
    }
    *count = end - commands;
    _collectPVoices(driver);
    return end;
}

/* __allocParam: pop one available synthesizer parameter record. */
ALParam *__allocParam(void)
{
    ALParam *update = 0;
    ALSynth *drvr = &alGlobals->drvr;

    if (drvr->paramList) {
        update = drvr->paramList;
        drvr->paramList = drvr->paramList->next;
        update->next = 0;
    }
    return update;
}

/* __freeParam: push the record back onto the update pool. */
void __freeParam(ALParam *param) {
    param->next = alGlobals->drvr.paramList;
    alGlobals->drvr.paramList = param;
}

extern void alLink(ALLink *link, ALLink *list);
extern void alUnlink(ALLink *link);

/* _collectPVoices: move every lame physical voice back to the free list. */
void _collectPVoices(drvr)
ALSynth *drvr;
{
    ALLink *dl;

    while ((dl = drvr->pLameList.next) != 0) {
        alUnlink(dl);
        alLink(dl, &drvr->pFreeList);
    }
}

/* _freePVoice: move an allocated physical voice to the lame list. */
void _freePVoice(drvr, pvoice)
ALSynth *drvr;
PVoice *pvoice;
{
    alUnlink(&pvoice->node);
    alLink(&pvoice->node, &drvr->pLameList);
}

extern double alUsecScale; /* 1000000.0 (rodata) */
extern double alRoundHalf; /* 0.5 (rodata) */

/* _timeToSamplesNoRound: convert a duration in microseconds to sample frames. */
s32 _timeToSamplesNoRound(synth, micros)
ALSynth *synth;
s32 micros;
{
    float tmp;

    tmp = ((float) micros * (float) synth->outputRate / alUsecScale) + alRoundHalf;
    return (s32) tmp;
}

extern double synthesizer_rodata_0010;
extern double synthesizer_rodata_0018;

/* _timeToSamples: convert microseconds to 16-sample-aligned sample frames. */
s32 _timeToSamples(synth, micros)
ALSynth *synth;
s32 micros;
{
    float tmp;

    tmp = ((float) micros * (float) synth->outputRate / synthesizer_rodata_0010)
          + synthesizer_rodata_0018;
    return (s32) tmp & -16;
}

extern u8 synthesizer_rodata_0020;
extern u8 synthesizer_rodata_0024;

/* __nextSampleTime: find the player with the nearest pending callback. */
s32 __nextSampleTime(drvr, client)
ALSynth *drvr;
ALPlayer **client;
{
    ALMicroTime delta = 0x7FFFFFFF;
    ALPlayer *cl;

    if (drvr->head == 0) {
        __assert(&synthesizer_rodata_0020, &synthesizer_rodata_0024, 0x133);
    }
    *client = 0;

    for (cl = drvr->head; cl != 0; cl = cl->next) {
        if ((cl->samplesLeft - drvr->curSamples) < delta) {
            *client = cl;
            delta = cl->samplesLeft - drvr->curSamples;
        }
    }
    return (*client)->samplesLeft;
}
