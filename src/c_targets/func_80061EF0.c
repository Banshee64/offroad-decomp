#include "offroad_names.h"
#include "offroad_os.h"
extern char __osThreadTail;
void func_80061EF0(OSMesgQueue *queue, void *buffer, int count) {
    queue->mtqueue = (OSThread *)&__osThreadTail;
    queue->fullqueue = (OSThread *)&__osThreadTail;
    queue->validCount = 0;
    queue->first = 0;
    queue->msgCount = count;
    queue->msg = buffer;
}
