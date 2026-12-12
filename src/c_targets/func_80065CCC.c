#include "offroad_names.h"
#include "offroad_audio_semantic.h"

extern unsigned int osVirtualToPhysical(void *);

SemanticAcmd *_saveBuffer(
    SemanticFx *r, short *currPtr, int buff, int count, SemanticAcmd *p
) {
    SemanticAcmd *ptr = p;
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
        SEMANTIC_SET_BUFFER(ptr++, 0, 0, buff, beforeEnd << 1);
        SEMANTIC_SAVE_BUFFER(ptr++, osVirtualToPhysical(currPtr));
        SEMANTIC_SET_BUFFER(ptr++, 0, 0, buff + (beforeEnd << 1), afterEnd << 1);
        SEMANTIC_SAVE_BUFFER(ptr++, osVirtualToPhysical(r->base));
        SEMANTIC_SET_BUFFER(ptr++, 0, 0, 0, count << 1);
    } else {
        SEMANTIC_SET_BUFFER(ptr++, 0, 0, buff, count << 1);
        SEMANTIC_SAVE_BUFFER(ptr++, osVirtualToPhysical(currPtr));
    }
    return ptr;
}
