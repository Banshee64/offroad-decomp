#include "offroad_names.h"
typedef struct {
    int active;
    int pad;
    void *cmd_queue;
} SemanticPiDevMgr;
extern SemanticPiDevMgr D_80085A70;
void *osPiGetCmdQueue(void) {
    if (!D_80085A70.active) return 0;
    return D_80085A70.cmd_queue;
}
