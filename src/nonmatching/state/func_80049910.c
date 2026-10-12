#include "offroad_scheduler_matching.h"
extern u32 *D_80106000;
extern u32 D_80101F90[], D_80100200[];
extern s32 D_800969AC;
extern u32 D_8007F970, D_8007F9AC, D_8007F9A8, D_8007F96C;
extern float func_8004239C(s32, float *);
extern u32 func_8002837C(float *);
extern void func_80004278(u32 *), func_80043FBC(u32, u32), func_80043FF0(void);
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#define KEEP(value) ((void)0)
#define FLOAT_WAIT(value, code) ((void)0)
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#define KEEP(value) __asm__ volatile("" : "=r"(value) : "0"(value))
#define FLOAT_WAIT(value, code) __asm__ volatile(code : "=f"(value) : "0"(value) : "memory")
#endif

void func_80049910(void)
{
    LOCAL(u32 *, context, "$4") = D_80106000;
    LOCAL(u32 *, object, "$17");
    LOCAL(u32, origin_first, "$19");
    LOCAL(u32, origin_second, "$18");
    LOCAL(u32, index, "$6");
    LOCAL(u32, bit, "$5");
    LOCAL(u32, bitmask, "$7");
    LOCAL(u32, mask, "$2");
    LOCAL(u32, flags, "$3");
    LOCAL(u32, clear, "$4");
    LOCAL(float, progress, "$f20");
    LOCAL(float, scale, "$f22");
    LOCAL(float, second, "$f24");
    LOCAL(float, term, "$f0");
    LOCAL(float, factor, "$f2");
    LOCAL(u32 *, word, "$3");
    LOCAL(u32 *, base, "$2");
    LOCAL(float *, output, "$16");
    LOCAL(u32, coordinate, "$5");
    float first, value;
    u32 difference;
    LOCAL(u32, converted, "$2");
    object = (u32 *)(unsigned long)context[5];
    object[5] &= ~D_8007F9A8;
    index = ((u16 *)object)[14];
    flags = context[6];
    D_80100200[index] = flags;
    difference = object[16] - flags;
    bit = index & 31;
    if ((s32)bit > 0) {
        mask = 1;
        KEEP(mask);
        bitmask = mask << bit;
    } else {
        mask = 1;
        KEEP(mask);
        bitmask = (u32)((s32)mask >> bit);
    }
    index >>= 5;
    KEEP(index);
    base = D_80101F90;
    KEEP(base);
    flags = index << 2;
    KEEP(flags);
    word = (u32 *)(flags + (unsigned long)base);
    KEEP(word);
    *word |= bitmask;
    second = func_8004239C(difference, &first);
    origin_first = object[15];
    origin_second = object[17];
    D_80106000[6] = 0;
    do {
        factor = 9.0f;
        FLOAT_WAIT(factor, "nop");
        term = (float)D_800969AC;
        FLOAT_WAIT(term, "nop");
        term *= factor;
        base = D_80106000;
        *(volatile float *)&value = term;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(term), "r"(base) : "memory");
#endif
        progress = ((float *)base)[6] + term;
        ((float *)base)[6] = progress;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(progress) : "memory");
#endif
        term = first;
        FLOAT_WAIT(term, "");
        term *= progress;
        scale = 11930465.0f;
        FLOAT_WAIT(scale, "nop");
        term *= scale;
        output = &value;
        KEEP(output);
        value = term;
        converted = func_8002837C(output);
        FLOAT_WAIT(second, "nop");
        term = second * progress;
        FLOAT_WAIT(term, "nop");
        term *= scale;
        coordinate = origin_first - converted;
        object[15] = coordinate;
        value = term;
        converted = func_8002837C(output);
        term = 90.0f;
        FLOAT_WAIT(term, "nop");
#ifndef OFFROAD_HOST_TEST
        __asm__("nop" : "=r"(converted)
                : "0"(converted) : "$5");
#endif
        coordinate = origin_second - converted;
        object[17] = coordinate;
        if (progress >= term) break;
        func_80043FBC(0, 1);
    } while (1);
    if (object[5] & D_8007F970) func_80004278(object);
    mask = D_8007F9AC;
    flags = object[5];
    clear = D_8007F96C;
    object[22] = 0;
    flags &= ~mask;
    clear = ~clear;
    ((volatile u32 *)object)[5] = flags;
    flags &= clear;
    ((volatile u32 *)object)[5] = flags;
    func_80043FF0();
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
