#include "offroad_names.h"
#include "offroad_libaudio.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
/*
 * alSaveParam: AL_FILTER_SET_SOURCE (1) sets the source, AL_FILTER_SET_DRAM (6)
 * the output address.
 */
int alSaveParam(void *filter, int paramID, void *param) {
    ALSave *a = (ALSave *)filter;
    int pp = (int)param;

    switch (paramID) {
        case 1:
            a->filter.source = param;
            break;
        case 6:
            a->dramout = pp;
            break;
        default:
            break;
    }
    return 0;
}
