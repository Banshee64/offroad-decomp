#include "offroad_dma_matching.h"
extern s32 D_8006DA10;
extern u32 *D_80106000;
extern void func_8003B138(void);
extern u32 *func_80043E28(void (*)(void), u32);
void func_8003B0AC(void)
{
    s32 i;
    for (i = 0; i < D_8006DA10; i++) {
        u32 *object = func_80043E28(func_8003B138, 0xC00);
        s32 j;
        object[5] = i;
        for (j = 1; j < 8; j++) object[j + 5] = 0;
    }
    D_80106000[9] = 255;
    D_80106000[12] = 255;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
