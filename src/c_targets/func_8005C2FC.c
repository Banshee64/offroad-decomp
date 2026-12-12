#include "offroad_names.h"
extern void *alGlobals;
extern void alSynDelete(void *globals);

/* alClose: delete the supplied synthesizer while the global remains visible. */
void func_8005C2FC(void *globals)
{
    if (alGlobals != 0) {
        alSynDelete(globals);
        alGlobals = 0;
    }
}
