/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern unsigned char gSectionFlags[256];

void TrackClearSectionFlags(void) {
    int i = 255;
    unsigned char *p = &gSectionFlags[255];
    for (; i >= 0; i--) *p-- = 0;
}
