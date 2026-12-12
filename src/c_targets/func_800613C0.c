#include "offroad_names.h"
typedef struct {
    int active;
    void *thread;
    void *command_queue;
    void *event_queue;
    void *access_queue;
    void *dma;
    void *edma;
} SemanticPiManager;
typedef struct {
    unsigned short type;
    unsigned char priority;
    unsigned char status;
    void *return_queue;
    void *dram_address;
    unsigned int device_address;
    unsigned int size;
    void *pi_handle;
} SemanticPiMessage;
extern SemanticPiManager D_80085A70;
extern void *func_800684C0(void);
extern int func_800622B0(void *queue, void *message, int flags);
extern int osSendMesg(void *queue, void *message, int flags);
int func_800613C0(
    SemanticPiMessage *message, int priority, int direction,
    unsigned int device_address, void *dram_address, unsigned int size,
    void *return_queue
) {
    register int result;
    if (!D_80085A70.active) return -1;
    if (direction == 0) message->type = 11;
    else message->type = 12;
    message->priority = priority;
    message->return_queue = return_queue;
    message->dram_address = dram_address;
    message->device_address = device_address;
    message->size = size;
    message->pi_handle = 0;
    if (priority == 1)
        result = func_800622B0(func_800684C0(), message, 0);
    else
        result = osSendMesg(func_800684C0(), message, 0);
    return result;
}
