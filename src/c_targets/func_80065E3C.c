#include "offroad_names.h"
#include "offroad_libaudio.h"

extern unsigned int osVirtualToPhysical(void *);

/* _filterBuffer: runs the reverb section's low-pass (one-pole) filter over DMEM buff. */
Acmd *_filterBuffer(
    ALLowPass *lp, int buff, int count, Acmd *p
) {
    Acmd *ptr = p;

    aSetBuffer(ptr++, 0, buff, buff, count << 1);
    aLoadADPCM(ptr++, 32, osVirtualToPhysical(lp->fcvec.fccoef));
    aPoleFilter(ptr++, lp->first, lp->fgain,
                osVirtualToPhysical(lp->fstate));
    lp->first = 0;
    return ptr;
}
