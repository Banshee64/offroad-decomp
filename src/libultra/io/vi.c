/* libultra: __osViInit. One retail object (vi.o in the SDK archive). */
/* module: 0x80066270 0x80066380 */
#include "offroad_names.h"
#include "offroad_os.h"

extern __OSViContext __osViContexts[2];
extern __OSViContext *__osViCurr;
extern OSViMode osViModeNtscLan1;
extern OSViMode osViModePalLan1;
extern OSViMode osViModeMpalLan1;
extern void bzero(void *address, int size);
extern void __osViSwapContext(void);
/*
 * __osViInit: clears both VI contexts, makes the next one use the LAN1 mode for the
 * TV type with framebuffer 0x80000000, waits for the line counter to pass the
 * top and swaps it in.
 */
void __osViInit(void) {
    bzero(__osViContexts, sizeof(__osViContexts));
    __osViCurr = &__osViContexts[0];
    __osViNext = &__osViContexts[1];
    __osViNext->retraceCount = 1;
    __osViCurr->retraceCount = 1;
    __osViNext->framep = (void *)0x80000000;
    __osViCurr->framep = (void *)0x80000000;
    if (osTvType == 0) __osViNext->modep = &osViModePalLan1;
    else if (osTvType == 2) __osViNext->modep = &osViModeMpalLan1;
    else __osViNext->modep = &osViModeNtscLan1;
    __osViNext->state = 0x20;
    __osViNext->control = __osViNext->modep->comRegs.ctrl;
    while (*(volatile unsigned int *)0xA4400010 > 10) {
    }
    *(volatile unsigned int *)0xA4400000 = 0;
    __osViSwapContext();
}
