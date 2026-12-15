/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_audio.h"
#include "offroad_os.h"
/* Query the controllers and return 1 if port index has nothing in its pak slot. */
int PadHasNoPak(int index) {
    int result;
    osContStartQuery(&gSiQueue);
    osRecvMesg(&gSiQueue, 0, 1);
    osContGetQuery(gContStatus);
    result = (gContStatus[index].status & 1) ^ 1;
    return result;
}
