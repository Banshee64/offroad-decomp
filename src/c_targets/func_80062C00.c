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
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
unsigned long long func_80062C00(SemanticInsertTimer *timer) {
    SemanticInsertTimer *position;
    unsigned long long time;
    unsigned int saved;
    saved = func_80061D00();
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
    func_80061D20(saved);
    return time;
}
