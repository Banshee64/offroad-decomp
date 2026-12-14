#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void alFilterNew(void *, void *, void *, int);
extern void alSavePull(void);
extern void alSaveParam(void);

/* alSaveNew: save filter (writes the final mix to DRAM); no output buffer yet. */
void alSaveNew(ALSave *f) {
    alFilterNew(f, alSavePull, alSaveParam, AL_SAVE);
    f->dramout = 0;
    f->first = 1;
}
