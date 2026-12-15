#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"
/* __osPiCreateAccessQueue and __osPiGetAccess (libultra piacs.c). Retail
   inlines the create call into the get function (fresh address loads for each
   call), so both share one source range. */
extern int __osPiAccessQueueEnabled;
extern OSMesgQueue __osPiAccessQueue;
extern OSMesg piAccessBuf;
__inline__ void __osPiCreateAccessQueue(void) {
    __osPiAccessQueueEnabled = 1;
    osCreateMesgQueue(&__osPiAccessQueue, &piAccessBuf, 1);
    osSendMesg(&__osPiAccessQueue, 0, 0);
}
void __osPiGetAccess(void) {
    void *message;
    if (!__osPiAccessQueueEnabled) {
        __osPiCreateAccessQueue();
    }
    osRecvMesg(&__osPiAccessQueue, &message, 1);
}
