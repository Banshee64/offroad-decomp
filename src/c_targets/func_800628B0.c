#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticStartThread SemanticStartThread;
struct SemanticStartThread {
    SemanticStartThread *next;
    int priority;
    SemanticStartThread **queue;
    SemanticStartThread *tlnext;
    unsigned short state;
};
extern SemanticStartThread *D_80085AD8;
extern SemanticStartThread *D_80085AE0;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068C34(SemanticStartThread **queue);
extern void func_80068D3C(SemanticStartThread **queue, SemanticStartThread *thread);
extern SemanticStartThread *func_80068D84(SemanticStartThread **queue);
extern void func_80068D94(void);
void osStartThread(SemanticStartThread *thread) {
    register unsigned int saved = func_80061D00();
    switch (thread->state) {
    case 8:
        thread->state = 2;
        func_80068D3C(&D_80085AD8, thread);
        break;
    case 1:
        if (thread->queue == 0 || thread->queue == &D_80085AD8) {
            thread->state = 2;
            func_80068D3C(&D_80085AD8, thread);
        } else {
            thread->state = 8;
            func_80068D3C(thread->queue, thread);
            func_80068D3C(&D_80085AD8, func_80068D84(thread->queue));
        }
        break;
    }
    if (D_80085AE0 == 0) {
        func_80068D94();
    } else if (D_80085AE0->priority < D_80085AD8->priority) {
        D_80085AE0->state = 2;
        func_80068C34(&D_80085AD8);
    }
    func_80061D20(saved);
}
