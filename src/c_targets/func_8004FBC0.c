/* kmc-flags: -g */
#include "offroad_types.h"

extern int gTickCallback;

/* Set the callback the retrace (or PAL timer) handler calls each tick. */
void VideoSetTickCallback(int callback) {
    gTickCallback = callback;
}
