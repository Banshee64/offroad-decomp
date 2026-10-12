#include "offroad_dma_matching.h"

extern u32 D_8007F96C;
extern u32 D_8006D388[], D_8006D2B4[];
extern u32 *D_800D425C;
extern s32 func_8002886C(u32);
extern void func_8002EBBC(void);
extern u32 *func_80043E28(u32, u32);
extern u32 *func_80043CF0(u32, u32);

/* Same attachment protocol as 8002851C, using the alternate child allocator. */
u32 *func_80028648(u32 *input, u32 slot, u32 group)
{
    u32 *object = input;
    u32 index = slot;
    DMA_LOCAL(u32, packed, "$18");
    DMA_LOCAL(u32 *, task, "$3");
    DMA_LOCAL(u32 *, child, "$4");
    SCHEDULER_RESULT(u32 *, result);
    DMA_LOCAL(u32, code, "$4");
    DMA_LOCAL(u32, identity, "$3");
    u32 token;
    s32 present;
    object[5] &= ~D_8007F96C;
    packed = (group << 16) | 0xA00;
    present = func_8002886C(D_8006D388[index]);
    task = 0;
    if (!present) {
        task = func_80043E28((u32)(unsigned long)func_8002EBBC, packed);
        if (!task) {
failed:
            result = 0; goto done;
        }
    }
    code = D_8006D2B4[index];
    D_800D425C = task;
    token = 0;
    if (code) {
        child = func_80043E28(code, packed);
        if (!child) goto failed;
        child[5] = (u32)(unsigned long)object;
        child[24] = 2;
        object[22] = (u32)(unsigned long)child;
        object[5] |= D_8007F96C;
        token = child[3];
    }
    /* The child allocator may replace the published companion pointer. */
    DMA_KEEP(index);
    child = D_800D425C;
    if (child) {
        child[6] = token;
        child[5] = (u32)(unsigned long)object;
        identity = D_8006D388[index];
        child[24] = 1;
        child[7] = identity;
    }
    result = D_800D425C;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
