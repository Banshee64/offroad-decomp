#include "offroad_names.h"
#include "offroad_audio.h"
extern void alSynDelete(void *globals);

/* alClose: delete the supplied synthesizer while the global remains visible. */
void alClose(void *globals)
{
    if (alGlobals != 0) {
        alSynDelete(globals);
        alGlobals = 0;
    }
}
