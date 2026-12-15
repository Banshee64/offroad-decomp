#include "offroad_scheduler_matching.h"
#include "offroad_os.h"

/* osContGetQuery: decode the status replies into data; the bit pattern of
 * present controllers is dropped. */
void osContGetQuery(OSContStatus *data) {
    u8 pattern;
    __osContGetInitData(&pattern, data);
}
