/* libultra: osSetEventMesg. One retail object (seteventmesg.o in the SDK archive). */
/* module: 0x800626A0 0x80062700 */
#include "offroad_names.h"
#include "offroad_os.h"

extern __OSEventState __osEventStateTab[]; /* __osEventStateTab */
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
/* osSetEventMesg: registers the queue and message sent when OS event `event` fires. */
void osSetEventMesg(OSEvent event, OSMesgQueue *mq, OSMesg msg) {
    __OSEventState *es;
    unsigned int savedMask = __osDisableInt();
    es = &__osEventStateTab[event];
    es->messageQueue = mq;
    es->message = msg;
    __osRestoreInt(savedMask);
}
