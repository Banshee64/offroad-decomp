#include "offroad_scheduler_matching.h"
extern u8 D_8012C508[];
extern volatile s32 D_800849F0;
extern void *func_8005B5BC(void);
extern u32 func_8005C0E0(s32, void *);
extern void *func_8005C3C0(void *, s32, void *, s32, u32);
extern void func_8005C15C(s32, void *, void *);

void func_80050128(void)
{
    u32 size = func_8005C0E0(0, func_8005B5BC());
    void *memory = func_8005C3C0(0, 0, D_8012C508, 1, size);
    func_8005C15C(0, func_8005B5BC(), memory);
    D_800849F0 = 1;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
