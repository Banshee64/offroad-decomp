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
} SemanticAuxBus;
extern void func_80064F50(void *, void *, void *, int);
extern void func_80064110(void);
extern void func_800641EC(void);
void func_80063500(SemanticAuxBus *bus, void *sources, int max_sources) {
    func_80064F50(bus, func_80064110, func_800641EC, 6);
    bus->source_count = 0;
    bus->max_sources = max_sources;
    bus->sources = sources;
}
