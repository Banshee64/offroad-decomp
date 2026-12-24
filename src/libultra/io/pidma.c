/* libultra: osPiStartDma. One retail object (pidma.o in the SDK archive). */
/* module: 0x800613C0 0x80061470 */
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern OSDevMgr __osPiDevMgr;
extern void *osPiGetCmdQueue(void);
/* osPiStartDma: fill an I/O message for a PI read or write and queue it
 * on the PI manager (jammed at the front for high priority). */
int osPiStartDma(
    OSIoMesg *message, int priority, int direction,
    unsigned int device_address, void *dram_address, unsigned int size,
    OSMesgQueue *return_queue
) {
    register int result;
    if (!__osPiDevMgr.active) return -1;
    if (direction == 0) message->hdr.type = 11;
    else message->hdr.type = 12;
    message->hdr.pri = priority;
    message->hdr.retQueue = return_queue;
    message->dramAddr = dram_address;
    message->devAddr = device_address;
    message->size = size;
    message->piHandle = 0;
    if (priority == 1)
        result = osJamMesg(osPiGetCmdQueue(), message, 0);
    else
        result = osSendMesg(osPiGetCmdQueue(), message, 0);
    return result;
}
