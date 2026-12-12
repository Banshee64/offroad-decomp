/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gSiQueue[], gSiMesgs[], gContPattern[], gContStatus[][4];
extern void func_80061EF0(void *, void *, int);
extern void osSetEventMesg(int, void *, int);
extern int osContInit(void *, void *, void *), osContSetCh(int);
void PadSiInit(void) {
    func_80061EF0(gSiQueue, gSiMesgs, 2);
    osSetEventMesg(5, gSiQueue, 0);
    osContInit(gSiQueue, gContPattern, gContStatus);
    osContSetCh(2);
}
