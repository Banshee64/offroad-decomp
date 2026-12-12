#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticAuxParamFilter SemanticAuxParamFilter;
struct SemanticAuxParamFilter {
    SemanticAuxParamFilter *source;
    void *handler;
    void *set_param;
    short input;
    short output;
    int type;
};
typedef struct {
    SemanticAuxParamFilter filter;
    int source_count;
    int max_sources;
    SemanticAuxParamFilter **sources;
} SemanticAuxParamBus;
int alAuxBusParam(void *filter, int parameter_id, void *parameter) {
    SemanticAuxParamBus *bus = (SemanticAuxParamBus *)filter;
    SemanticAuxParamFilter **sources = bus->sources;

    switch (parameter_id) {
    case 2:
        sources[bus->source_count++] = (SemanticAuxParamFilter *)parameter;
        break;
    default:
        break;
    }
    return 0;
}
