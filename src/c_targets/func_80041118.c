/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern void (*volatile D_8012C350)(void);

void func_80041118(void)
{
    for (;;) {
        D_8012C350();
    }
}
