#include "offroad_names.h"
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
extern void alFilterNew(void *, void *, void *, int);
extern void alMainBusPull(void);
extern void alMainBusParam(void);
void alMainBusNew(SemanticMainBus *bus, void *sources, int max_sources) {
    alFilterNew(bus, alMainBusPull, alMainBusParam, 7);
    bus->source_count = 0;
    bus->max_sources = max_sources;
    bus->sources = sources;
}
