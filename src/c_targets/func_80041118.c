/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern void (*volatile gFrameFunc)(void);

/* Main loop: call the current frame function forever. */
void GameLoop(void)
{
    for (;;) {
        gFrameFunc();
    }
}
