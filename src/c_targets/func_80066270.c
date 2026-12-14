#include "offroad_names.h"
#include "offroad_os.h"
/* OFFROAD_TRAILING_ZERO_PADDING */
extern int osTvType;
extern __OSViContext __osViContexts[2];
extern __OSViContext *D_80085E10; /* __osViCurr */
extern __OSViContext *D_80085E14; /* __osViNext */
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
    D_80085E10 = &__osViContexts[0];
    D_80085E14 = &__osViContexts[1];
    D_80085E14->retraceCount = 1;
    D_80085E10->retraceCount = 1;
    D_80085E14->framep = (void *)0x80000000;
    D_80085E10->framep = (void *)0x80000000;
    if (osTvType == 0) D_80085E14->modep = &osViModePalLan1;
    else if (osTvType == 2) D_80085E14->modep = &osViModeMpalLan1;
    else D_80085E14->modep = &osViModeNtscLan1;
    D_80085E14->state = 0x20;
    D_80085E14->control = D_80085E14->modep->comRegs.ctrl;
    while (*(volatile unsigned int *)0xA4400010 > 10) {
    }
    *(volatile unsigned int *)0xA4400000 = 0;
    __osViSwapContext();
}
