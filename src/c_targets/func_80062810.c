#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticSetTimer SemanticSetTimer;
struct SemanticSetTimer {
    SemanticSetTimer *next;
    SemanticSetTimer *prev;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
};
extern SemanticSetTimer *D_80085AF0;
extern unsigned long long func_80062C00(SemanticSetTimer *timer);
extern void func_80062BA0(unsigned long long time);
int osSetTimer(
    SemanticSetTimer *timer, unsigned long long value,
    unsigned long long interval, void *queue, void *message
) {
    unsigned long long time;
    timer->next = 0;
    timer->prev = 0;
    timer->value = value;
    timer->interval = interval;
    if (value == 0) timer->value = interval;
    timer->queue = queue;
    timer->message = message;
    time = func_80062C00(timer);
    if (D_80085AF0->next == timer) func_80062BA0(time);
    return 0;
}
