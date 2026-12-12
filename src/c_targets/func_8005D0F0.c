#include "offroad_names.h"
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

extern void alFxNew(SemanticFx *, void *, void *);
extern int alFxParam(void *, int, void *);
extern int alMainBusParam(void *, int, void *);

/* alSynAllocFX: construct an effect and connect auxiliary and main buses. */
SemanticFx *alSynAllocFX(AudioSynthBuses *synth, short bus, void *config, void *heap)
{
    alFxNew(&synth->aux_bus[bus].effect, config, heap);
    alFxParam(&synth->aux_bus[bus].effect, 1, &synth->aux_bus[bus]);
    alMainBusParam(synth->main_bus, 2, &synth->aux_bus[bus].effect);
    return &synth->aux_bus[bus].effect;
}
