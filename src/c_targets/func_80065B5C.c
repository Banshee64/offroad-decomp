#include "offroad_names.h"
#include "offroad_libaudio.h"

extern unsigned int osVirtualToPhysical(void *);

/*
 * _loadBuffer: loads count samples of the circular delay line from currPtr into
 * DMEM buff, in two pieces when it wraps past the end.
 */
Acmd *_loadBuffer(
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
        aSetBuffer(ptr++, 0, buff, 0, beforeEnd << 1);
        aLoadBuffer(ptr++, osVirtualToPhysical(currPtr));
        aSetBuffer(ptr++, 0, buff + (beforeEnd << 1), 0, afterEnd << 1);
        aLoadBuffer(ptr++, osVirtualToPhysical(r->base));
    } else {
        aSetBuffer(ptr++, 0, buff, 0, count << 1);
        aLoadBuffer(ptr++, osVirtualToPhysical(currPtr));
    }
    aSetBuffer(ptr++, 0, 0, 0, count << 1);
    return ptr;
}
