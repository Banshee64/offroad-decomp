#include "offroad_names.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef struct {
    unsigned int input;
    unsigned int output;
    short ffcoef;
    short fbcoef;
    short gain;
    short pad;
    float rsinc;
    float rsval;
    int rsdelta;
    float rsgain;
    void *lp;
    void *rs;
} SemanticDelay;

float _doModFunc(SemanticDelay *d, int count) {
    float val;

    d->rsval += d->rsinc * count;
    d->rsval = (d->rsval > 2.0) ? d->rsval - (2.0 * 2) : d->rsval;
    val = d->rsval;
    val = (val < 0) ? -val : val;
    val -= 2.0 / 2;
    return d->rsgain * val;
}
