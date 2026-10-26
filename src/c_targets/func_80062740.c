/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticPriorityThread {
    struct SemanticPriorityThread *next;
    int priority;
    struct SemanticPriorityThread **queue;
    struct SemanticPriorityThread *tlnext;
    unsigned short state;
} SemanticPriorityThread;
extern SemanticPriorityThread *D_80085AD8;
extern SemanticPriorityThread *D_80085AE0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_800629D0(
    SemanticPriorityThread **queue, SemanticPriorityThread *thread
);
extern void func_80068C34(SemanticPriorityThread **queue);
extern void func_80068D3C(
    SemanticPriorityThread **queue, SemanticPriorityThread *thread
);
void func_80062740(SemanticPriorityThread *thread, int priority) {
    register unsigned int saved = func_80061D00();
    if (thread == 0) thread = D_80085AE0;
    if (thread->priority != priority) {
        thread->priority = priority;
        if (thread != D_80085AE0 && thread->state != 1) {
            func_800629D0(thread->queue, thread);
            func_80068D3C(thread->queue, thread);
        }
        if (D_80085AE0->priority < D_80085AD8->priority) {
            D_80085AE0->state = 2;
            func_80068C34(&D_80085AD8);
        }
    }
    func_80061D20(saved);
}
