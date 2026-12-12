/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern int osPfsAllocateFile(void *, u16, u32, u8 *, u8 *, int, int *);
extern u8 gSiQueue[], gContStatus[][4];
extern int osContStartQuery(void *), func_800623F0(void *, void *, int);
extern void osContGetQuery(void *);
int PakAllocateFile(void *a, u32 b, u32 c, u8 *d, u8 *e, int *f) {
    int result = osPfsAllocateFile(a, (u16)b, c, d, e, 0x800, f);
    return result;
}
int PadIsConnected(int index) {
    int result;
    osContStartQuery(gSiQueue);
    func_800623F0(gSiQueue, 0, 1);
    osContGetQuery(gContStatus);
    result = gContStatus[index][3] == 0;
    return result;
}
