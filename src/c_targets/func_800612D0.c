#include "offroad_names.h"
#include "offroad_os.h"
/* __osPiCreateAccessQueue and __osPiGetAccess (libultra piacs.c). Retail
   inlines the create call into the get function (fresh address loads for each
   call), so both share one source range. */
extern int __osPiAccessQueueEnabled;
extern OSMesgQueue __osPiAccessQueue;
extern OSMesg piAccessBuf;
extern void func_80061EF0(OSMesgQueue *queue, void *buffer, int count);
extern int osSendMesg(OSMesgQueue *queue, void *message, int flags);
extern int func_800623F0(OSMesgQueue *queue, void **message, int flags);
__inline__ void __osPiCreateAccessQueue(void) {
    __osPiAccessQueueEnabled = 1;
    func_80061EF0(&__osPiAccessQueue, &piAccessBuf, 1);
    osSendMesg(&__osPiAccessQueue, 0, 0);
}
void __osPiGetAccess(void) {
    void *message;
    if (!__osPiAccessQueueEnabled) {
        __osPiCreateAccessQueue();
    }
    func_800623F0(&__osPiAccessQueue, &message, 1);
}
