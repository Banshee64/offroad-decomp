#include "offroad_names.h"
#include "offroad_audio_semantic.h"

extern unsigned int osVirtualToPhysical(void *);

SemanticAcmd *_filterBuffer(
    SemanticLowPass *lp, int buff, int count, SemanticAcmd *p
) {
    SemanticAcmd *ptr = p;

    SEMANTIC_SET_BUFFER(ptr++, 0, buff, buff, count << 1);
    SEMANTIC_LOAD_ADPCM(ptr++, 32, osVirtualToPhysical(lp->fcvec.fccoef));
    SEMANTIC_POLE_FILTER(ptr++, lp->first, lp->fgain,
                         osVirtualToPhysical(lp->fstate));
    lp->first = 0;
    return ptr;
}
