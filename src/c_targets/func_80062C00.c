#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticInsertTimer SemanticInsertTimer;
struct SemanticInsertTimer {
    SemanticInsertTimer *next;
    SemanticInsertTimer *prev;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
};
extern SemanticInsertTimer *D_80085AF0;
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int mask);
unsigned long long __osInsertTimer(SemanticInsertTimer *timer) {
    SemanticInsertTimer *position;
    unsigned long long time;
    unsigned int saved;
    saved = __osDisableInt();
    for (position = D_80085AF0->next, time = timer->value;
         position != D_80085AF0 && time > position->value;
         time -= position->value, position = position->next) {
    }
    timer->value = time;
    if (position != D_80085AF0) position->value -= time;
    timer->next = position;
    timer->prev = position->prev;
    position->prev->next = timer;
    position->prev = timer;
    __osRestoreInt(saved);
    return time;
}
