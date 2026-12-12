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
extern unsigned long long __osInsertTimer(SemanticSetTimer *timer);
extern void __osSetTimerIntr(unsigned long long time);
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
    time = __osInsertTimer(timer);
    if (D_80085AF0->next == timer) __osSetTimerIntr(time);
    return 0;
}
