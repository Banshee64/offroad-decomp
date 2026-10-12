#include "offroad_scheduler_matching.h"
extern u8 D_801067D8[], D_80100148[], D_800970D4[], D_80092928[][4];
extern void func_80061EF0(void *, void *, int);
extern void func_800626A0(int, void *, int);
extern int func_8005E710(void *, void *, void *), func_8005EA50(int);
void func_8004D5F0(void) {
    func_80061EF0(D_801067D8, D_80100148, 2);
    func_800626A0(5, D_801067D8, 0);
    func_8005E710(D_801067D8, D_800970D4, D_80092928);
    func_8005EA50(2);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
