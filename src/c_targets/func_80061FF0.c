typedef struct OSThread {
    int pad0;
    int priority;
} OSThread;

extern OSThread *__osRunningThread;

int func_80061FF0(OSThread *thread) {
    if (thread == 0) {
        thread = __osRunningThread;
    }

    return thread->priority;
}
