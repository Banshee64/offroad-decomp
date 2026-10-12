#include "offroad_scheduler_matching.h"
extern int func_8005EAB0(void *, u16, u32, u8 *, u8 *, int, int *);
extern u8 D_801067D8[], D_80092928[][4];
extern int func_8005E460(void *), func_800623F0(void *, void *, int);
extern void func_8005E4E0(void *);
int func_8004D65C(void *a, u32 b, u32 c, u8 *d, u8 *e, int *f) {
    SCHEDULER_RESULT(int, result) = func_8005EAB0(a, (u16)b, c, d, e, 0x800, f);
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
int func_8004D694(int index) {
    SCHEDULER_RESULT(int, result);
    func_8005E460(D_801067D8);
    func_800623F0(D_801067D8, 0, 1);
    func_8005E4E0(D_80092928);
    result = D_80092928[index][3] == 0;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
