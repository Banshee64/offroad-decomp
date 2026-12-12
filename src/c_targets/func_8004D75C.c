/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gSiQueue[], gContStatus[][4];
extern int osContStartQuery(void *), func_800623F0(void *, void *, int);
extern void osContGetQuery(void *);
extern int osPfsFileState(void *, int, void *), osPfsFreeBlocks(void *, int *);
int PadHasNoPak(int index) {
    int result;
    osContStartQuery(gSiQueue);
    func_800623F0(gSiQueue, 0, 1);
    osContGetQuery(gContStatus);
    result = (gContStatus[index][2] & 1) ^ 1;
    return result;
}
