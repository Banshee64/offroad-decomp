/* kmc-flags: -g */
#include "offroad_types.h"

extern int gTickCallback;

void VideoSetTickCallback(int value) {
    gTickCallback = value;
}
