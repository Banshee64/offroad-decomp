/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_race.h"

/* Main loop: call the current frame function forever. */
void GameLoop(void)
{
    for (;;) {
        gFrameFunc();
    }
}
