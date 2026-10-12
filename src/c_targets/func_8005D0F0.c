#include "offroad_audio_semantic.h"

typedef struct {
    unsigned char pad[0x20];
    SemanticFx effect;
} AudioAuxBus;

typedef struct {
    unsigned char pad[0x30];
    void *main_bus;
    AudioAuxBus *aux_bus;
} AudioSynthBuses;

extern void func_80062E74(SemanticFx *, void *, void *);
extern int func_80065740(void *, int, void *);
extern int func_800650B0(void *, int, void *);

/* alSynAllocFX: construct an effect and connect auxiliary and main buses. */
SemanticFx *func_8005D0F0(AudioSynthBuses *synth, short bus, void *config, void *heap)
{
    func_80062E74(&synth->aux_bus[bus].effect, config, heap);
    func_80065740(&synth->aux_bus[bus].effect, 1, &synth->aux_bus[bus]);
    func_800650B0(synth->main_bus, 2, &synth->aux_bus[bus].effect);
    return &synth->aux_bus[bus].effect;
}
