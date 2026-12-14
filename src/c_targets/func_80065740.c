#include "offroad_names.h"
/*
 * alFxParam: AL_FILTER_SET_SOURCE (1) stores the source filter (the first word of
 * the ALFilter header); other parameters are ignored.
 */
int alFxParam(int *filterSource, int paramID, int param) {
    if (paramID == 1) {
        *filterSource = param;
    }
    return 0;
}
