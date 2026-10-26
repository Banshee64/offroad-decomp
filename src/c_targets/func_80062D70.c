/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticYieldThread {
    void *next;
    int priority;
    void *queue;
    void *tlnext;
    short state;
} SemanticYieldThread;
extern SemanticYieldThread *D_80085AE0;
extern SemanticYieldThread *D_80085AD8;
extern unsigned int func_80061D00(void);
extern void func_80061D20(unsigned int mask);
extern void func_80068C34(SemanticYieldThread **queue);
void func_80062D70(void) {
    unsigned int saved = func_80061D00();
    D_80085AE0->state = 2;
    func_80068C34(&D_80085AD8);
    func_80061D20(saved);
}
