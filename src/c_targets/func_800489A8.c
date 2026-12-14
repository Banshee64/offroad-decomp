/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern unsigned char gSectionFlags[256];

/* Clear all 256 section flags. */
void TrackClearSectionFlags(void) {
    int i = 255;
    unsigned char *flag = &gSectionFlags[255];
    for (; i >= 0; i--) *flag-- = 0;
}
