#ifndef OFFROAD_AUDIO_SEMANTIC_H
#define OFFROAD_AUDIO_SEMANTIC_H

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

typedef struct SemanticResampler {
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

typedef struct SemanticLowPass {
    short fc;
    short fgain;
    int align;
    union {
        short fccoef[16];
        long long force_aligned;
    } fcvec;
    void *fstate;
    int first;
} SemanticLowPass;

typedef struct SemanticDelay {
    unsigned int input;
    unsigned int output;
    short ffcoef;
    short fbcoef;
    short gain;
    short align;
    float rsinc;
    float rsval;
    int rsdelta;
    float rsgain;
    SemanticLowPass *lp;
    SemanticResampler *rs;
} SemanticDelay;

typedef struct SemanticFx {
    SemanticFilter filter;
    short *base;
    short *input;
    unsigned int length;
    SemanticDelay *delay;
    unsigned char sectionCount;
    unsigned char pad[3];
    SemanticSetParam paramHdl;
} SemanticFx;

#define SEMANTIC_SHIFTL(value, shift, width) \
    ((unsigned int)(((unsigned int)(value) & ((0x01 << (width)) - 1)) << (shift)))

#define SEMANTIC_CLEAR_BUFFER(pkt, destination, count) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = SEMANTIC_SHIFTL(2, 24, 8) | SEMANTIC_SHIFTL(destination, 0, 24); \
    _a->w1 = (unsigned int)(count); \
}
#define SEMANTIC_DMEM_MOVE(pkt, input, output, count) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = SEMANTIC_SHIFTL(10, 24, 8) | SEMANTIC_SHIFTL(input, 0, 24); \
    _a->w1 = SEMANTIC_SHIFTL(output, 16, 16) | SEMANTIC_SHIFTL(count, 0, 16); \
}
#define SEMANTIC_LOAD_ADPCM(pkt, count, address) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = SEMANTIC_SHIFTL(11, 24, 8) | SEMANTIC_SHIFTL(count, 0, 24); \
    _a->w1 = (unsigned int)(address); \
}
#define SEMANTIC_LOAD_BUFFER(pkt, address) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = SEMANTIC_SHIFTL(4, 24, 8); \
    _a->w1 = (unsigned int)(address); \
}
#define SEMANTIC_MIX(pkt, flags, gain, input, output) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = SEMANTIC_SHIFTL(12, 24, 8) | SEMANTIC_SHIFTL(flags, 16, 8) | \
             SEMANTIC_SHIFTL(gain, 0, 16); \
    _a->w1 = SEMANTIC_SHIFTL(input, 16, 16) | SEMANTIC_SHIFTL(output, 0, 16); \
}
#define SEMANTIC_POLE_FILTER(pkt, flags, gain, state) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = SEMANTIC_SHIFTL(14, 24, 8) | SEMANTIC_SHIFTL(flags, 16, 8) | \
             SEMANTIC_SHIFTL(gain, 0, 16); \
    _a->w1 = (unsigned int)(state); \
}
#define SEMANTIC_RESAMPLE(pkt, flags, pitch, state) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = SEMANTIC_SHIFTL(5, 24, 8) | SEMANTIC_SHIFTL(flags, 16, 8) | \
             SEMANTIC_SHIFTL(pitch, 0, 16); \
    _a->w1 = (unsigned int)(state); \
}
#define SEMANTIC_SAVE_BUFFER(pkt, address) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = SEMANTIC_SHIFTL(6, 24, 8); \
    _a->w1 = (unsigned int)(address); \
}
#define SEMANTIC_SET_BUFFER(pkt, flags, input, output, count) { \
    SemanticAcmd *_a = (SemanticAcmd *)(pkt); \
    _a->w0 = SEMANTIC_SHIFTL(8, 24, 8) | SEMANTIC_SHIFTL(flags, 16, 8) | \
             SEMANTIC_SHIFTL(input, 0, 16); \
    _a->w1 = SEMANTIC_SHIFTL(output, 16, 16) | SEMANTIC_SHIFTL(count, 0, 16); \
}

#endif
