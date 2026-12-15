/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"


/* Set the callback the retrace (or PAL timer) handler calls each tick. */
void VideoSetTickCallback(void (*callback)(void)) {
    gTickCallback = callback;
}
