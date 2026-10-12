#include "offroad_scheduler_matching.h"

typedef struct {
    void *message_thread_queue;
    void *full_thread_queue;
    s32 valid_count;
    s32 first;
    s32 message_count;
    void **messages;
} OffroadLeoMessageQueue;

typedef struct {
    OffroadLeoMessageQueue *queue;
    void *message;
} OffroadLeoEventState;

extern OffroadLeoEventState D_8012C178[];
extern void *D_80085AD8;
extern void *func_80068D84(void **queue);
extern void func_80068D3C(void **queue, void *thread);

/* __osLeoResume: post the PI event and wake one waiting message receiver. */
void func_8006974C(void)
{
    OffroadLeoEventState *event;
    OffroadLeoMessageQueue *queue;
    s32 slot;

    event = &D_8012C178[8];
    queue = event->queue;
    if (queue == 0 || queue->valid_count >= queue->message_count)
        return;
    slot = (queue->first + queue->valid_count) % queue->message_count;
    queue->messages[slot] = event->message;
    queue->valid_count++;
    if (*(void **)queue->message_thread_queue != 0)
        func_80068D3C(&D_80085AD8, func_80068D84((void **)&queue->message_thread_queue));
}
