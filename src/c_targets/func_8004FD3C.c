#include "offroad_scheduler_matching.h"
#include "offroad_dma_matching.h"

extern volatile s32 D_80000300, D_800963D8, D_8006EC20, D_8012C208;
extern volatile u32 D_800971A0, D_8009698C, D_80097134, D_800928D0;
extern volatile u32 D_80084D60, D_80084D5C, D_80085620, D_8008561C;
extern volatile u32 D_800851C0, D_800851BC, D_800851CC, D_800851D0;
extern volatile u32 D_800839CC, D_800839D0;
extern void func_8005E400(s32);
extern void func_80052B18(void);
extern void func_8004DB7C(s32);

void func_8004FD3C(void)
{
    DMA_LOCAL(u32, a, "$2");
    DMA_LOCAL(u32, b, "$3");
    DMA_LOCAL(u32, c, "$4");
    DMA_LOCAL(u32, d, "$5");
    s32 region = D_80000300;
    if (region == 1) {
        a = D_800971A0; b = D_8009698C;
        DMA_KEEP(a); DMA_KEEP(b);
        D_80084D60 = a; D_80084D5C = b;
        DMA_NOP();
    } else if (region == 2) {
        a = D_800971A0; b = D_8009698C;
        DMA_KEEP(a); DMA_KEEP(b);
        D_80085620 = a; D_8008561C = b;
        DMA_NOP();
    } else {
        a = D_800971A0; b = D_8009698C;
        c = D_80097134; d = D_800928D0;
        DMA_KEEP(a); DMA_KEEP(b); DMA_KEEP(c); DMA_KEEP(d);
        D_800851C0 = a; D_800851BC = b;
        D_800851CC = c; D_800851D0 = d;
    }
    D_800963D8 = 0;
    __asm__ volatile("" ::: "memory");
    func_8005E400(1);
    D_8006EC20 = -1;
    D_8012C208 = 1;
    DMA_NOP();
    func_80052B18();
    func_8004DB7C(0);
    func_8004DB7C(0);
    func_8004DB7C(1);
    func_8004DB7C(1);
    D_800839CC = 0;
    D_800839D0 = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
