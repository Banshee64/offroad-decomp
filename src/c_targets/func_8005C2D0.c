#include "offroad_names.h"
#include "offroad_audio.h"

/* alInit: publish the first synthesizer before running its constructor. */
void alInit(void *globals, void *config)
{
    if (alGlobals == 0) {
        alGlobals = globals;
        alSynNew(globals, config);
    }
}
