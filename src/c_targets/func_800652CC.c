#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct SemanticFilter SemanticFilter;
typedef int (*SemanticSetParam)(void *, int, void *);
struct SemanticFilter {
    SemanticFilter *source;
    void *handler;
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

int alResampleParam(void *filter, int paramID, void *param) {
    SemanticFilter *f = (SemanticFilter *)filter;
    SemanticResampler *r = (SemanticResampler *)filter;
    union {
        float f;
        int i;
    } data;

    switch (paramID) {
        case 1:
            f->source = (SemanticFilter *)param;
            break;
        case 4:
            r->delta = 0.0;
            r->first = 1;
            r->motion = 0;
            r->upitch = 0;
            if (f->source)
                f->source->setParam(f->source, 4, 0);
            break;
        case 9:
            r->motion = 1;
            if (f->source)
                f->source->setParam(f->source, 9, 0);
            break;
        case 7:
            data.i = (int)param;
            r->ratio = data.f;
            break;
        case 8:
            r->upitch = 1;
            break;
        default:
            if (f->source)
                f->source->setParam(f->source, paramID, param);
            break;
    }
    return 0;
}
