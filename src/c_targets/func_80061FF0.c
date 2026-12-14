#include "offroad_names.h"
#include "offroad_os.h"
extern OSThread *__osRunningThread;

/* osGetThreadPri: priority of a thread (0 means the running thread). */
int osGetThreadPri(OSThread *thread) {
    if (thread == 0) {
        thread = __osRunningThread;
    }

    return thread->priority;
}
