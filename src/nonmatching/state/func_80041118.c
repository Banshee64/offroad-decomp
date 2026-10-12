#include "offroad_dma_matching.h"
extern void (*volatile D_8012C350)(void);

void func_80041118(void)
{
    for (;;) {
        D_8012C350();
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile(".set nomove");
#endif
    }
}
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
