/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gCollFaceStride;
extern void CollFindFace(void *context);

/* Alternate scan stride for the shared context-processing helper. */
void CollFindFace24(void *context) {
    gCollFaceStride = 0x18;
    CollFindFace(context);
}

