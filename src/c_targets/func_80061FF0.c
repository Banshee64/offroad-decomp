#include "offroad_names.h"
#include "offroad_os.h"
extern OSThread *__osRunningThread;

int osGetThreadPri(OSThread *thread) {
    if (thread == 0) {
        thread = __osRunningThread;
    }

    return thread->priority;
}
