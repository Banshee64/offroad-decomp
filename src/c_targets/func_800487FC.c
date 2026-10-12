#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif

extern void func_80004160(void), func_800440E8(s32, s32);
extern void func_80044300(void), func_800489A8(void);
extern void func_80042BD8(u8 *, u8 *, u8 *);
extern void func_80049210(u32), func_800489CC(void);
extern u32 func_80045020(s32);
extern void func_80044C14(u32, s32), func_80045124(s32);
extern u8 *D_80100100;
extern u32 D_80096338, D_80103AFC;
extern s32 D_800969B0, D_80102058;
extern u32 *D_80102060;
extern u32 D_801001AC[], D_801001BC[], D_800CF60C[], D_8010389C[];
extern u32 D_8012C368[], D_80103AD8[], D_8009713C[], D_80096A48[];
extern u32 D_80101F90[], D_800D5520[];

void func_800487FC(u32 *state, s32 slot)
{
    s32 i, j, last;
    SCHEDULER_RESULT(s32, count);
    u32 base, value;
    u32 *a, *b, *c, *d, *e, *f, *g, *h;
#ifndef OFFROAD_HOST_TEST
    u32 frame_padding[2];
    /* Retain the original frame's unused local space. */
#endif
    func_80004160();
    func_800440E8(0xA00, 0xA00);
    func_80044300();
    func_800489A8();
    func_80042BD8(D_80100100, D_80100100 + 0x3C, D_80100100 + 0xC);
    i = 0;
    h = D_80096A48;
    g = D_8009713C;
    f = D_80103AD8;
    e = D_8012C368;
    d = D_8010389C;
    c = D_800CF60C;
    b = D_801001BC;
    base = state[3];
    a = D_801001AC;
    value = base + ((u32)slot << 4);
    D_80103AFC = base;
    do {
        a[i] = 0;
        b[i] = 0;
        c[i] = slot;
        d[i] = slot;
        e[i] = slot;
        f[i] = value;
        g[i] = value;
        h[i] = value;
    } while (++i < 2);
    count = D_800969B0 >> 5;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(count) : "0"(count));
#endif
    j = 0;
    if (count > 0) {
        s32 limit = count;
        do {
            D_80101F90[j] = 0;
        } while (++j < limit);
    }
    last = D_80102058;
    for (j = 0; j <= last; j++)
        D_800D5520[j] = D_80102060[j];
    func_80049210(D_80096338);
    func_800489CC();
    func_80044C14(func_80045020(0), 0);
    func_80045124(0);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=m"(frame_padding));
#endif
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
