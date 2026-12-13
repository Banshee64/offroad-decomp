#include "offroad_names.h"
#include "offroad_os.h"
extern OSDevMgr D_80085A70; /* __osPiDevMgr */
extern void *osPiGetCmdQueue(void);
extern int osJamMesg(void *queue, void *message, int flags);
extern int osSendMesg(void *queue, void *message, int flags);
int func_800613C0(
    OSIoMesg *message, int priority, int direction,
    unsigned int device_address, void *dram_address, unsigned int size,
    OSMesgQueue *return_queue
) {
    register int result;
    if (!D_80085A70.active) return -1;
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
