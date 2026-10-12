#include "offroad_types.h"

typedef struct AudioParam {
    struct AudioParam *next;
} AudioParam;

typedef struct {
    u8 pad[0x2C];
    AudioParam *param_list;
} AudioSynthParams;

extern AudioSynthParams *alGlobals;

/* __allocParam: pop one available synthesizer parameter record. */
AudioParam *func_8005C88C()
{
    AudioParam *update = 0;
    AudioSynthParams *synth = alGlobals;

    if (synth->param_list) {
        update = synth->param_list;
        synth->param_list = synth->param_list->next;
        update->next = 0;
    }
    return update;
}
