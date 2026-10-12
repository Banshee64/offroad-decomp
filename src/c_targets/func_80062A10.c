typedef struct SemanticTimer {
    struct SemanticTimer *next;
    struct SemanticTimer *prev;
    unsigned long long interval;
    unsigned long long value;
    void *queue;
    void *message;
} SemanticTimer;
extern SemanticTimer *D_80085AF0;
extern unsigned long long D_80097160;
extern unsigned int D_80090438;
extern unsigned int D_8009613C;
void func_80062A10(void) {
    SemanticTimer *timer = D_80085AF0;
    D_80097160 = 0;
    D_80090438 = 0;
    D_8009613C = 0;
    timer->value = 0;
    timer->interval = 0;
    timer->prev = timer;
    timer->next = timer;
    timer->queue = 0;
    timer->message = 0;
}
