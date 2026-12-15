#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_audio.h"
extern char __osThreadTail;
/* osCreateMesgQueue: empty message queue over a caller buffer of count
 * messages, both thread queues at __osThreadTail. */
void osCreateMesgQueue(OSMesgQueue *queue, OSMesg *buffer, int count) {
    queue->mtqueue = (OSThread *)&__osThreadTail;
    queue->fullqueue = (OSThread *)&__osThreadTail;
    queue->validCount = 0;
    queue->first = 0;
    queue->msgCount = count;
    queue->msg = buffer;
}
