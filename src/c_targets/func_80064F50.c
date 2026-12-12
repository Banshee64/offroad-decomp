#include "offroad_names.h"
typedef struct {
    void *source;
    void *handler;
    void *setParam;
    short inp;
    short outp;
    int type;
} SemanticFilter;
void alFilterNew(SemanticFilter *filter, void *handler, void *setParam, int type) {
    filter->source = 0;
    filter->handler = handler;
    filter->setParam = setParam;
    filter->inp = 0;
    filter->outp = 0;
    filter->type = type;
}
