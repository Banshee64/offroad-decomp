#include "offroad_names.h"
#include "offroad_audio_semantic.h"

typedef struct {
    unsigned char pad[0x44];
    int outputRate;
} SemanticSynth;
typedef struct {
    SemanticSynth drvr;
} SemanticGlobals;
extern SemanticGlobals *alGlobals;
extern void init_lpfilter(SemanticLowPass *);

int alFxParamHdl(void *filter, int paramID, void *param) {
    SemanticFx *f = (SemanticFx *)filter;
    int p = (paramID - 2) % 8;
    int s = (paramID - 2) / 8;
    int val = *(int *)param;

    switch (p) {
        case 0:
            f->delay[s].input = (unsigned int)val & 0xFFFFFFF8;
            break;
        case 1:
            f->delay[s].output = (unsigned int)val & 0xFFFFFFF8;
            break;
        case 3:
            f->delay[s].ffcoef = (short)val;
            break;
        case 2:
            f->delay[s].fbcoef = (short)val;
            break;
        case 4:
            f->delay[s].gain = (short)val;
            break;
        case 5:
            f->delay[s].rsinc = ((((float)val) / 1000) * 2.0) /
                                alGlobals->drvr.outputRate;
            break;
        case 6:
            f->delay[s].rsgain = (((float)val) / 173123.404906676) *
                                 (f->delay[s].output - f->delay[s].input);
            break;
        case 7:
            if (f->delay[s].lp) {
                f->delay[s].lp->fc = (short)val;
                init_lpfilter(f->delay[s].lp);
            }
            break;
    }
    return 0;
}
