#include "offroad_names.h"
#include "offroad_libaudio.h"

/* __freeParam: push the record back onto the update pool. */
void __freeParam(ALParam *param) {
    param->next = alGlobals->drvr.paramList;
    alGlobals->drvr.paramList = param;
}
