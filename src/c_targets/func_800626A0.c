/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct { void *queue; void *message; } SemanticEventState;
extern SemanticEventState D_8012C178[];
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
void func_800626A0(int event, void *queue, void *message) {
    SemanticEventState *state;
    unsigned int saved = func_80061D00();
    state = &D_8012C178[event];
    state->queue = queue;
    state->message = message;
    func_80061D20(saved);
}
