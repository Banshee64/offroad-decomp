#include "offroad_synth_driver.h"

extern void *func_8005C3C0(void *, int, void *, int, int);
extern void func_800635B8(void *);
extern void func_80063500(void *, void *, int);
extern void func_8006355C(void *, void *, int);
extern void *func_8005D0F0(SynthDriver *, short, void *, void *);
extern int func_800650B0(void *, int, void *);
extern void func_8005C32C(SynthLink *, SynthLink *);
extern void func_800633C4(void *, void *, void *);
extern int func_80063DE0(void *, int, void *);
extern void func_80063474(void *, void *);
extern int func_800652CC(void *, int, void *);
extern void func_8006330C(void *, void *);
extern int func_8006476C(void *, int, void *);
extern int func_800641EC(void *, int, void *);
extern int func_80066070(void *, int, void *);

/* alSynNew: assemble the output chain, physical voices and update pool.
 * The former 8005C570 label is an internal branch join, not a function. */
void func_8005C410(SynthDriver *driver, SynthConfig *config)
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
    func_800635B8(save);
    driver->output = save;
    driver->aux_bus = func_8005C3C0(0, 0, heap, 1, 0x4c);
    driver->aux_count = 1;
    sources = func_8005C3C0(0, 0, heap, config->max_physical, sizeof(void *));
    func_80063500(driver->aux_bus, sources, config->max_physical);
    driver->main_bus = func_8005C3C0(0, 0, heap, 1, 0x20);
    sources = func_8005C3C0(0, 0, heap, config->max_physical, sizeof(void *));
    func_8006355C(driver->main_bus, sources, config->max_physical);
    if (config->effect != 0)
        func_8005D0F0(driver, 0, config, heap);
    else
        func_800650B0(driver->main_bus, 2, driver->aux_bus);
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
        func_800633C4(voice->decoder, driver->dma, heap);
        func_80063DE0(voice->decoder, 1, 0);
        func_80063474(voice->resampler, heap);
        func_800652CC(voice->resampler, 1, voice->decoder);
        func_8006330C(voice->envmixer, heap);
        func_8006476C(voice->envmixer, 1, voice->resampler);
        func_800641EC(driver->aux_bus, 2, voice->envmixer);
        voice->channel = voice->envmixer;
    }
    func_80066070(save, 1, driver->main_bus);
    params = func_8005C3C0(0, 0, heap, config->max_updates, sizeof(SynthParam));
    driver->params = 0;
    for (i = 0; i < config->max_updates; i++) {
        param = &params[i];
        param->next = driver->params;
        driver->params = param;
    }
    driver->heap = heap;
}
