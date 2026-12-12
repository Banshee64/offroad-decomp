#include "offroad_names.h"
typedef struct SemanticFilter SemanticFilter;
struct SemanticFilter {
    SemanticFilter *source;
    void *handler;
    void *setParam;
    short inp;
    short outp;
    int type;
};
typedef struct {
    SemanticFilter filter;
    int sourceCount;
    int maxSources;
    SemanticFilter **sources;
} SemanticMainBus;

int alMainBusParam(void *filter, int paramID, void *param) {
    SemanticMainBus *m = (SemanticMainBus *)filter;
    SemanticFilter **sources = m->sources;

    switch (paramID) {
        case 2:
            sources[m->sourceCount++] = (SemanticFilter *)param;
            break;
        default:
            break;
    }
    return 0;
}
