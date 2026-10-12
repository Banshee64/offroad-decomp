typedef struct {
    void *source;
    void *handler;
    void *set_param;
    short inp;
    short outp;
    int type;
    int source_count;
    int max_sources;
    void *sources;
} SemanticMainBus;
extern void func_80064F50(void *, void *, void *, int);
extern void func_80064F70(void);
extern void func_800650B0(void);
void func_8006355C(SemanticMainBus *bus, void *sources, int max_sources) {
    func_80064F50(bus, func_80064F70, func_800650B0, 7);
    bus->source_count = 0;
    bus->max_sources = max_sources;
    bus->sources = sources;
}
