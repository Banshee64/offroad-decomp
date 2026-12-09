/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gSiQueue[], gContStatus[][4];
extern int func_8005E460(void *), func_800623F0(void *, void *, int);
extern void func_8005E4E0(void *);
extern int func_8005F960(void *, int, void *), func_8005FD30(void *, int *);
int PadHasNoPak(int index) {
    int result;
    func_8005E460(gSiQueue);
    func_800623F0(gSiQueue, 0, 1);
    func_8005E4E0(gContStatus);
    result = (gContStatus[index][2] & 1) ^ 1;
    return result;
}
