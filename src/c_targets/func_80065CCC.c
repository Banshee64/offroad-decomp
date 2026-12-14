#include "offroad_names.h"
#include "offroad_libaudio.h"

extern unsigned int osVirtualToPhysical(void *);

/*
 * _saveBuffer: stores count samples from DMEM buff into the circular delay line at
 * currPtr, in two pieces when it wraps past the end.
 */
Acmd *_saveBuffer(
    ALFx *r, short *currPtr, int buff, int count, Acmd *p
) {
    Acmd *ptr = p;
    int afterEnd;
    int beforeEnd;
    short *updatedPtr;
    short *delayEnd;

    delayEnd = &r->base[r->length];
    if (currPtr < r->base)
        currPtr += r->length;
    updatedPtr = currPtr + count;

    if (updatedPtr > delayEnd) {
        afterEnd = updatedPtr - delayEnd;
        beforeEnd = delayEnd - currPtr;
        aSetBuffer(ptr++, 0, 0, buff, beforeEnd << 1);
        aSaveBuffer(ptr++, osVirtualToPhysical(currPtr));
        aSetBuffer(ptr++, 0, 0, buff + (beforeEnd << 1), afterEnd << 1);
        aSaveBuffer(ptr++, osVirtualToPhysical(r->base));
        aSetBuffer(ptr++, 0, 0, 0, count << 1);
    } else {
        aSetBuffer(ptr++, 0, 0, buff, count << 1);
        aSaveBuffer(ptr++, osVirtualToPhysical(currPtr));
    }
    return ptr;
}
