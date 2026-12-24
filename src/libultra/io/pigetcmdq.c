/* libultra: osPiGetCmdQueue. One retail object (pigetcmdq.o in the SDK archive). */
/* module: 0x800684C0 0x800684E0 */
#include "offroad_names.h"
#include "offroad_os.h"

extern OSDevMgr __osPiDevMgr;
/* osPiGetCmdQueue: the PI manager's command queue, or 0 before osCreatePiManager. */
void *osPiGetCmdQueue(void) {
    if (!__osPiDevMgr.active) return 0;
    return __osPiDevMgr.cmdQueue;
}
