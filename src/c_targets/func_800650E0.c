#include "offroad_names.h"
typedef struct SemanticAcmd {
    unsigned int w0;
    unsigned int w1;
} SemanticAcmd;
typedef struct SemanticFilter SemanticFilter;
typedef SemanticAcmd *(*SemanticHandler)(void *, short *, int, int, SemanticAcmd *);
typedef int (*SemanticSetParam)(void *, int, void *);
struct SemanticFilter {
    SemanticFilter *source;
    SemanticHandler handler;
    SemanticSetParam setParam;
    short inp;
    short outp;
    int type;
};
typedef struct {
    SemanticFilter filter;
    void *state;
    float ratio;
    int upitch;
    float delta;
    int first;
    void *ctrlList;
    void *ctrlTail;
    int motion;
} SemanticResampler;
extern unsigned int osVirtualToPhysical(void *);

#define SEMANTIC_DMEM_MOVE(pkt, input, output, count) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = 0x0A000000 | ((input) & 0x00FFFFFF); \
    _a->w1 = (((unsigned int)(output) & 0xFFFF) << 16) | \
             ((unsigned int)(count) & 0xFFFF); \
}
#define SEMANTIC_SET_BUFFER(pkt, input, output, count) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = 0x08000000 | ((unsigned int)(input) & 0xFFFF); \
    _a->w1 = (((unsigned int)(output) & 0xFFFF) << 16) | \
             ((unsigned int)(count) & 0xFFFF); \
}
#define SEMANTIC_RESAMPLE(pkt, flags, pitch, state) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = 0x05000000 | (((unsigned int)(flags) & 0xFF) << 16) | \
             ((unsigned int)(pitch) & 0xFFFF); \
    _a->w1 = (state); \
}

SemanticAcmd *alResamplePull(
    void *filter, short *outp, int outCnt, int sampleOffset, SemanticAcmd *p
) {
    SemanticResampler *f = (SemanticResampler *)filter;
    SemanticAcmd *ptr = p;
    short inp;
    int inCount;
    SemanticFilter *source = f->filter.source;
    int incr;
    float finCount;

    inp = 320;
    if (!outCnt)
        return ptr;

    if (f->upitch) {
        ptr = source->handler(source, &inp, outCnt, sampleOffset, p);
        SEMANTIC_DMEM_MOVE(ptr++, inp, *outp, outCnt << 1);
    } else {
        if (f->ratio > 1.99996) f->ratio = 1.99996;
        f->ratio = (int)(f->ratio * 32768);
        f->ratio = f->ratio / 32768;
        finCount = f->delta + (f->ratio * (float)outCnt);
        inCount = (int)finCount;
        f->delta = finCount - (float)inCount;
        ptr = source->handler(source, &inp, inCount, sampleOffset, p);
        incr = (int)(f->ratio * 32768);
        SEMANTIC_SET_BUFFER(ptr++, inp, *outp, outCnt << 1);
        SEMANTIC_RESAMPLE(ptr++, f->first, incr, osVirtualToPhysical(f->state));
        f->first = 0;
    }
    return ptr;
}
