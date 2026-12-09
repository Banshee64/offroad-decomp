/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gCollFaceStride;
extern void CollFindFace(void *context);

/* Configure the scan stride used by the shared context-processing helper. */
void CollFindFace28(void *context) {
    gCollFaceStride = 0x1C;
    CollFindFace(context);
}

