#include "offroad_names.h"
#include "offroad_audio.h"

/* alClose: delete the supplied synthesizer while the global remains visible. */
void alClose(void *globals)
{
    if (alGlobals != 0) {
        alSynDelete(globals);
        alGlobals = 0;
    }
}
