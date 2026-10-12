#include "offroad_audio_semantic.h"

extern void __assert(char *, char *, int);
extern SemanticAcmd *func_80065944(
    SemanticFx *, SemanticDelay *, int, int, SemanticAcmd *
);
extern SemanticAcmd *func_80065B5C(
    SemanticFx *, short *, int, int, SemanticAcmd *
);
extern SemanticAcmd *func_80065CCC(
    SemanticFx *, short *, int, int, SemanticAcmd *
);
extern SemanticAcmd *func_80065E3C(
    SemanticLowPass *, int, int, SemanticAcmd *
);

#define SEMANTIC_SWAP(input, output) { \
    short temporary = output; \
    output = input; \
    input = temporary; \
}

SemanticAcmd *func_80065390(
    void *filter, short *outp, int outCount, int sampleOffset, SemanticAcmd *p
) {
    SemanticAcmd *ptr = p;
    SemanticFx *r = (SemanticFx *)filter;
    SemanticFilter *source = r->filter.source;
    short i;
    short buff1;
    short buff2;
    short input;
    short output;
    short *inPtr;
    short *outPtr;
    short gain;
    short *prevOutPtr = 0;
    SemanticDelay *d;
    SemanticDelay *pd;

    if (!source) __assert("EX", "reverb.c", 76);
    ptr = source->handler(source, outp, outCount, sampleOffset, p);

    input = 1728;
    output = 2048;
    buff1 = 0;
    buff2 = 320;

    SEMANTIC_SET_BUFFER(ptr++, 0, 0, 0, outCount << 1);
    SEMANTIC_MIX(ptr++, 0, 0xDA83, 1728, input);
    SEMANTIC_MIX(ptr++, 0, 0x5A82, 2048, input);
    ptr = func_80065CCC(r, r->input, input, outCount, ptr);
    SEMANTIC_CLEAR_BUFFER(ptr++, output, outCount << 1);

    for (i = 0; i < r->sectionCount; i++) {
        d = &r->delay[i];
        inPtr = &r->input[-d->input];
        outPtr = &r->input[-d->output];

        if (inPtr == prevOutPtr) {
            SEMANTIC_SWAP(buff1, buff2);
        } else {
            ptr = func_80065B5C(r, inPtr, buff1, outCount, ptr);
        }
        ptr = func_80065944(r, d, buff2, outCount, ptr);

        if (d->ffcoef) {
            SEMANTIC_MIX(ptr++, 0, (unsigned short)d->ffcoef, buff1, buff2);
            if (!d->rs && !d->lp)
                ptr = func_80065CCC(r, outPtr, buff2, outCount, ptr);
        }
        if (d->fbcoef) {
            SEMANTIC_MIX(ptr++, 0, (unsigned short)d->fbcoef, buff2, buff1);
            ptr = func_80065CCC(r, inPtr, buff1, outCount, ptr);
        }
        if (d->lp)
            ptr = func_80065E3C(d->lp, buff2, outCount, ptr);
        if (!d->rs)
            ptr = func_80065CCC(r, outPtr, buff2, outCount, ptr);
        if (d->gain)
            SEMANTIC_MIX(ptr++, 0, (unsigned short)d->gain, buff2, output);

        prevOutPtr = &r->input[d->output];
    }

    r->input += outCount;
    if (r->input > &r->base[r->length])
        r->input -= r->length;

    SEMANTIC_DMEM_MOVE(ptr++, output, 1728, outCount << 1);
    return ptr;
}
