#include "offroad_names.h"
#include "offroad_os.h"
extern OSDevMgr D_80085A70; /* __osPiDevMgr */
/* osPiGetCmdQueue: the PI manager's command queue, or 0 before osCreatePiManager. */
void *osPiGetCmdQueue(void) {
    if (!D_80085A70.active) return 0;
    return D_80085A70.cmdQueue;
}
