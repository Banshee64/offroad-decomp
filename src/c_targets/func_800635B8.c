#include "offroad_names.h"
#include "offroad_libaudio.h"

extern void alFilterNew(void *, void *, void *, int);
extern void alSavePull(void);
extern void alSaveParam(void);

void alSaveNew(ALSave *f) {
    alFilterNew(f, alSavePull, alSaveParam, AL_SAVE);
    f->dramout = 0;
    f->first = 1;
}
