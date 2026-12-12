#include "offroad_names.h"
typedef struct SemanticInterruptTimer SemanticInterruptTimer;
struct SemanticInterruptTimer {
    SemanticInterruptTimer *next;
    SemanticInterruptTimer *prev;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
};
extern SemanticInterruptTimer *D_80085AF0;
extern unsigned int D_80103374;
extern unsigned int func_80061B60(void);
extern int osSendMesg(void *queue, void *message, int flags);
extern void func_80062BA0(unsigned long long time);
extern unsigned long long func_80062C00(SemanticInterruptTimer *timer);
extern void func_80068FF0(unsigned int count);
void func_80062A64(void) {
    SemanticInterruptTimer *timer;
    unsigned int count;
    unsigned int elapsed;
    if (D_80085AF0->next == D_80085AF0) return;
    while (1) {
        timer = D_80085AF0->next;
        if (timer == D_80085AF0) {
            func_80068FF0(0);
            D_80103374 = 0;
            break;
        }
        count = func_80061B60();
        elapsed = count - D_80103374;
        D_80103374 = count;
        if (elapsed < timer->value) {
            timer->value -= elapsed;
            func_80062BA0(timer->value);
            return;
        } else {
            timer->prev->next = timer->next;
            timer->next->prev = timer->prev;
            timer->next = 0;
            timer->prev = 0;
            if (timer->queue != 0) {
                osSendMesg(timer->queue, timer->message, 0);
            }
            if (timer->interval != 0) {
                timer->value = timer->interval;
                func_80062C00(timer);
            }
        }
    }
}
