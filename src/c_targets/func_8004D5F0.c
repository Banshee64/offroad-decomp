/* kmc-flags: -g */
#include "offroad_types.h"
extern u8 gSiQueue[], gSiMesgs[], gContPattern[], gContStatus[][4];
extern void func_80061EF0(void *, void *, int);
extern void func_800626A0(int, void *, int);
extern int func_8005E710(void *, void *, void *), func_8005EA50(int);
void PadSiInit(void) {
    func_80061EF0(gSiQueue, gSiMesgs, 2);
    func_800626A0(5, gSiQueue, 0);
    func_8005E710(gSiQueue, gContPattern, gContStatus);
    func_8005EA50(2);
}
