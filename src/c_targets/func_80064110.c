#include "offroad_names.h"
typedef struct SemanticAuxCommand {
    unsigned int w0;
    unsigned int w1;
} SemanticAuxCommand;
typedef struct SemanticAuxFilter SemanticAuxFilter;
typedef SemanticAuxCommand *(*SemanticAuxHandler)(
    SemanticAuxFilter *, short *, int, int, SemanticAuxCommand *
);
struct SemanticAuxFilter {
    SemanticAuxFilter *source;
    SemanticAuxHandler handler;
    void *set_param;
    short input;
    short output;
    int type;
};
typedef struct {
    SemanticAuxFilter filter;
    int source_count;
    int max_sources;
    SemanticAuxFilter **sources;
} SemanticAuxBus;
#define SEMANTIC_AUX_CLEAR_BUFFER(packet, destination, count) {     SemanticAuxCommand *_a = (SemanticAuxCommand *)(packet);     _a->w0 = 0x02000000 | ((destination) & 0x00FFFFFF);     _a->w1 = (unsigned int)(count); }
SemanticAuxCommand *alAuxBusPull(
    void *filter, short *output, int output_count, int sample_offset,
    SemanticAuxCommand *commands
) {
    SemanticAuxCommand *ptr = commands;
    SemanticAuxBus *bus = (SemanticAuxBus *)filter;
    SemanticAuxFilter **sources = bus->sources;
    int i;

    SEMANTIC_AUX_CLEAR_BUFFER(ptr++, 1728, output_count << 1);
    SEMANTIC_AUX_CLEAR_BUFFER(ptr++, 2048, output_count << 1);
    for (i = 0; i < bus->source_count; i++) {
        ptr = sources[i]->handler(
            sources[i], output, output_count, sample_offset, ptr
        );
    }
    return ptr;
}
