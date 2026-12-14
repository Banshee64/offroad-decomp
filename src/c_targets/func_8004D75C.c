/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_audio.h"
extern u8 gSiQueue[], gContStatus[][4];
extern int osContStartQuery(void *), osRecvMesg(void *, void *, int);
extern void osContGetQuery(void *);
extern int osPfsFileState(void *, int, void *), osPfsFreeBlocks(void *, int *);
/* Query the controllers and return 1 if port index has nothing in its pak slot. */
int PadHasNoPak(int index) {
    int result;
    osContStartQuery(gSiQueue);
    osRecvMesg(gSiQueue, 0, 1);
    osContGetQuery(gContStatus);
    result = (gContStatus[index][2] & 1) ^ 1;
    return result;
}
