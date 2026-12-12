#include "offroad_names.h"
typedef struct OSThread {
    int pad0;
    int priority;
} OSThread;

extern OSThread *__osRunningThread;

int osGetThreadPri(OSThread *thread) {
    if (thread == 0) {
        thread = __osRunningThread;
    }

    return thread->priority;
}
