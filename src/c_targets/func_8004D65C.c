/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern int func_8005EAB0(void *, u16, u32, u8 *, u8 *, int, int *);
extern u8 gSiQueue[], gContStatus[][4];
extern int func_8005E460(void *), func_800623F0(void *, void *, int);
extern void func_8005E4E0(void *);
int PakAllocateFile(void *a, u32 b, u32 c, u8 *d, u8 *e, int *f) {
    int result = func_8005EAB0(a, (u16)b, c, d, e, 0x800, f);
    return result;
}
int PadIsConnected(int index) {
    int result;
    func_8005E460(gSiQueue);
    func_800623F0(gSiQueue, 0, 1);
    func_8005E4E0(gContStatus);
    result = gContStatus[index][3] == 0;
    return result;
}
