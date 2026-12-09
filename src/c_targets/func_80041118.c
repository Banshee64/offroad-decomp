/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern void (*volatile gFrameFunc)(void);

void GameLoop(void)
{
    for (;;) {
        gFrameFunc();
    }
}
