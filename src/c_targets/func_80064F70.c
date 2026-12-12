#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticAcmd {
    unsigned int w0;
    unsigned int w1;
} SemanticAcmd;
typedef struct SemanticAudioFilter SemanticAudioFilter;
typedef SemanticAcmd *(*SemanticAudioHandler)(
    SemanticAudioFilter *, short *, int, int, SemanticAcmd *
);
struct SemanticAudioFilter {
    SemanticAudioFilter *source;
    SemanticAudioHandler handler;
    void *setParam;
    short inp;
    short outp;
    int type;
};
typedef struct {
    SemanticAudioFilter filter;
    int sourceCount;
    int maxSources;
    SemanticAudioFilter **sources;
} SemanticMainBus;
#define SEMANTIC_CLEAR_BUFFER(pkt, destination, count) {     SemanticAcmd *_a = (SemanticAcmd *)(pkt);     _a->w0 = 0x02000000 | ((destination) & 0x00FFFFFF);     _a->w1 = (unsigned int)(count); }
#define SEMANTIC_SET_BUFFER(pkt, count) {     SemanticAcmd *_a = (SemanticAcmd *)(pkt);     _a->w0 = 0x08000000;     _a->w1 = (unsigned int)(count) & 0xFFFF; }
#define SEMANTIC_MIX(pkt, input, output) {     SemanticAcmd *_a = (SemanticAcmd *)(pkt);     _a->w0 = 0x0C007FFF;     _a->w1 = ((input) << 16) | (output); }
SemanticAcmd *alMainBusPull(
    void *filter, short *outp, int outCount, int sampleOffset, SemanticAcmd *commands
) {
    SemanticAcmd *ptr = commands;
    SemanticMainBus *mainBus = (SemanticMainBus *)filter;
    SemanticAudioFilter **sources = mainBus->sources;
    int i;

    SEMANTIC_CLEAR_BUFFER(ptr++, 1088, outCount << 1);
    SEMANTIC_CLEAR_BUFFER(ptr++, 1408, outCount << 1);

    for (i = 0; i < mainBus->sourceCount; i++) {
        ptr = sources[i]->handler(sources[i], outp, outCount, sampleOffset, ptr);
        SEMANTIC_SET_BUFFER(ptr++, outCount << 1);
        SEMANTIC_MIX(ptr++, 1728, 1088);
        SEMANTIC_MIX(ptr++, 2048, 1408);
    }
    return ptr;
}
