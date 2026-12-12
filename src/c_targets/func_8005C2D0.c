#include "offroad_names.h"
extern void *alGlobals;
extern void alSynNew(void *globals, void *config);

/* alInit: publish the first synthesizer before running its constructor. */
void func_8005C2D0(void *globals, void *config)
{
    if (alGlobals == 0) {
        alGlobals = globals;
        alSynNew(globals, config);
    }
}
