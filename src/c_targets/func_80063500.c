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
} SemanticAuxBus;
extern void alFilterNew(void *, void *, void *, int);
extern void alAuxBusPull(void);
extern void alAuxBusParam(void);
void alAuxBusNew(SemanticAuxBus *bus, void *sources, int max_sources) {
    alFilterNew(bus, alAuxBusPull, alAuxBusParam, 6);
    bus->source_count = 0;
    bus->max_sources = max_sources;
    bus->sources = sources;
}
