#include "offroad_names.h"
#include "offroad_synth_driver.h"

extern void *func_8005C3C0(void *, int, void *, int, int);
extern void alSaveNew(void *);
extern void alAuxBusNew(void *, void *, int);
extern void alMainBusNew(void *, void *, int);
extern void *alSynAllocFX(SynthDriver *, short, void *, void *);
extern int alMainBusParam(void *, int, void *);
extern void func_8005C32C(SynthLink *, SynthLink *);
extern void alLoadNew(void *, void *, void *);
extern int alLoadParam(void *, int, void *);
extern void alResampleNew(void *, void *);
extern int alResampleParam(void *, int, void *);
extern void alEnvmixerNew(void *, void *);
extern int alEnvmixerParam(void *, int, void *);
extern int alAuxBusParam(void *, int, void *);
extern int alSaveParam(void *, int, void *);

/* alSynNew: assemble the output chain, physical voices and update pool.
 * The former 8005C570 label is an internal branch join, not a function. */
void alSynNew(SynthDriver *driver, SynthConfig *config)
{
    int i;
    SynthPhysicalVoice *voice, *voices;
    void *heap = config->heap;
    void *save, *sources;
    SynthParam *params, *param;

    driver->head = 0;
    driver->voice_count = config->max_physical;
    driver->current_samples = 0;
    driver->param_samples = 0;
    driver->output_rate = config->output_rate;
    driver->max_samples = 160;
    driver->dma = config->dma;
    save = func_8005C3C0(0, 0, heap, 1, 0x1c);
    alSaveNew(save);
    driver->output = save;
    driver->aux_bus = func_8005C3C0(0, 0, heap, 1, 0x4c);
    driver->aux_count = 1;
    sources = func_8005C3C0(0, 0, heap, config->max_physical, sizeof(void *));
    alAuxBusNew(driver->aux_bus, sources, config->max_physical);
    driver->main_bus = func_8005C3C0(0, 0, heap, 1, 0x20);
    sources = func_8005C3C0(0, 0, heap, config->max_physical, sizeof(void *));
    alMainBusNew(driver->main_bus, sources, config->max_physical);
    if (config->effect != 0)
        alSynAllocFX(driver, 0, config, heap);
    else
        alMainBusParam(driver->main_bus, 2, driver->aux_bus);
    driver->free_list.next = 0;
    driver->free_list.prev = 0;
    driver->lame_list.next = 0;
    driver->lame_list.prev = 0;
    driver->allocated_list.next = 0;
    driver->allocated_list.prev = 0;
    voices = func_8005C3C0(0, 0, heap, config->max_physical, sizeof(SynthPhysicalVoice));
    for (i = 0; i < config->max_physical; i++) {
        voice = &voices[i];
        func_8005C32C(&voice->link, &driver->free_list);
        voice->voice = 0;
        alLoadNew(voice->decoder, driver->dma, heap);
        alLoadParam(voice->decoder, 1, 0);
        alResampleNew(voice->resampler, heap);
        alResampleParam(voice->resampler, 1, voice->decoder);
        alEnvmixerNew(voice->envmixer, heap);
        alEnvmixerParam(voice->envmixer, 1, voice->resampler);
        alAuxBusParam(driver->aux_bus, 2, voice->envmixer);
        voice->channel = voice->envmixer;
    }
    alSaveParam(save, 1, driver->main_bus);
    params = func_8005C3C0(0, 0, heap, config->max_updates, sizeof(SynthParam));
    driver->params = 0;
    for (i = 0; i < config->max_updates; i++) {
        param = &params[i];
        param->next = driver->params;
        driver->params = param;
    }
    driver->heap = heap;
}
