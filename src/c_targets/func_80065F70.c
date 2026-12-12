#include "offroad_names.h"
typedef struct SemanticAcmd {
    unsigned int w0;
    unsigned int w1;
} SemanticAcmd;
typedef struct SemanticFilter SemanticFilter;
typedef SemanticAcmd *(*SemanticHandler)(void *, short *, int, int, SemanticAcmd *);
struct SemanticFilter {
    SemanticFilter *source;
    SemanticHandler handler;
    void *setParam;
    short inp;
    short outp;
    int type;
};
typedef struct {
    SemanticFilter filter;
    unsigned int dramout;
    int first;
} SemanticSave;
extern void __assert(char *, char *, int);

#define SEMANTIC_SET_BUFFER(pkt, count) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = 0x08000000; \
    _a->w1 = (unsigned int)(count) & 0xFFFF; \
}
#define SEMANTIC_INTERLEAVE(pkt, left, right) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = 0x0D000000; \
    _a->w1 = (((unsigned int)(left) & 0xFFFF) << 16) | \
             ((unsigned int)(right) & 0xFFFF); \
}
#define SEMANTIC_SAVE_BUFFER(pkt, address) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = 0x06000000; \
    _a->w1 = (unsigned int)(address); \
}

SemanticAcmd *alSavePull(
    void *filter, short *outp, int outCount, int sampleOffset, SemanticAcmd *p
) {
    SemanticAcmd *ptr = p;
    SemanticSave *f = (SemanticSave *)filter;
    SemanticFilter *source = f->filter.source;

    if (!source) __assert("EX", "save.c", 35);
    ptr = source->handler(source, outp, outCount, sampleOffset, ptr);
    SEMANTIC_SET_BUFFER(ptr++, outCount << 1);
    SEMANTIC_INTERLEAVE(ptr++, 1088, 1408);
    SEMANTIC_SET_BUFFER(ptr++, outCount << 2);
    SEMANTIC_SAVE_BUFFER(ptr++, f->dramout);
    return ptr;
}
