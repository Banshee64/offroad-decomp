#include "offroad_names.h"
#include "offroad_libaudio.h"

/* alSaveNew: save filter (writes the final mix to DRAM); no output buffer yet. */
void alSaveNew(ALSave *f) {
    alFilterNew(&f->filter, alSavePull, alSaveParam, AL_SAVE);
    f->dramout = 0;
    f->first = 1;
}
