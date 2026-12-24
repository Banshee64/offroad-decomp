/* libultra: osContStartQuery, osContGetQuery. One retail object (contquery.o in the SDK archive). */
/* module: 0x8005E460 0x8005E500 */
#include "offroad_scheduler_matching.h"
#include "offroad_audio.h"
#include "offroad_os.h"

extern u8 __osContLastCmd;
extern void __osSiGetAccess(void);
extern void __osSiRelAccess(void);

/* Submit a controller-status query, first flushing any pending PIF command. */
s32 osContStartQuery(OSMesgQueue *queue) {
    s32 result;

    __osSiGetAccess();
    if (__osContLastCmd != 0) {
        __osPackRequestData(0);
        __osSiRawStartDma(1, &__osContPifRam);
        osRecvMesg(queue, 0, 1);
    }
    result = __osSiRawStartDma(0, &__osContPifRam);
    __osContLastCmd = 0;
    __osSiRelAccess();
    return result;
}

/* osContGetQuery: decode the status replies into data; the bit pattern of
 * present controllers is dropped. */
void osContGetQuery(OSContStatus *data) {
    u8 pattern;
    __osContGetInitData(&pattern, data);
}
