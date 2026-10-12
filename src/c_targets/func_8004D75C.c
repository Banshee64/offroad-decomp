#include "offroad_scheduler_matching.h"
extern u8 D_801067D8[], D_80092928[][4];
extern int func_8005E460(void *), func_800623F0(void *, void *, int);
extern void func_8005E4E0(void *);
extern int func_8005F960(void *, int, void *), func_8005FD30(void *, int *);
int func_8004D75C(int index) {
    SCHEDULER_RESULT(int, result);
    func_8005E460(D_801067D8);
    func_800623F0(D_801067D8, 0, 1);
    func_8005E4E0(D_80092928);
    result = (D_80092928[index][2] & 1) ^ 1;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
