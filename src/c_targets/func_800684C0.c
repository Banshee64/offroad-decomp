typedef struct {
    int active;
    int pad;
    void *cmd_queue;
} SemanticPiDevMgr;
extern SemanticPiDevMgr D_80085A70;
void *func_800684C0(void) {
    if (!D_80085A70.active) return 0;
    return D_80085A70.cmd_queue;
}
