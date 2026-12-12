#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    void *source;
    void *handler;
    void *setParam;
    short inp;
    short outp;
    int type;
    int dramout;
    int first;
} SemanticSave;

int alSaveParam(void *filter, int paramID, void *param) {
    SemanticSave *a = (SemanticSave *)filter;
    int pp = (int)param;

    switch (paramID) {
        case 1:
            a->source = param;
            break;
        case 6:
            a->dramout = pp;
            break;
        default:
            break;
    }
    return 0;
}
