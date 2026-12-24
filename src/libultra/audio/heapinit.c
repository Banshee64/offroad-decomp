/* libaudio: func_8005C380. One retail object (heapinit.o in the SDK archive). */
/* module: 0x8005C380 0x8005C3C0 */
#include "offroad_libaudio.h"
#include "offroad_audio.h"

/* Audio heap init: align the base up to 16 bytes, then set the length, a
 * zero allocation count and the cursor. Covers 0x8005C380..0x8005C3C0;
 * 0x8005C3A0 is only the join label reached by the aligned arm's j. */

void alHeapInit(ALHeap *hp, u8 *base, s32 len) {
    s32 extraAlign = 16 - ((s32)base & 15);

    if (extraAlign != 16) {
        hp->base = base + extraAlign;
    } else {
        hp->base = base;
    }
    hp->len = len;
    hp->count = 0;
    hp->cur = hp->base;
}
