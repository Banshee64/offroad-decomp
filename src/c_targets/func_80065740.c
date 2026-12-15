#include "offroad_libaudio.h"
/*
 * alFxParam: AL_FILTER_SET_SOURCE (1) stores the source filter (the first word of
 * the ALFilter header); other parameters are ignored.
 */
s32 alFxParam(void *filter, s32 paramID, void *param) {
    if (paramID == AL_FILTER_SET_SOURCE) {
        ((ALFilter *)filter)->source = param;
    }
    return 0;
}
