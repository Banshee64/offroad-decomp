#include "offroad_scheduler_matching.h"
extern u32 *D_80106000;
extern u32 D_80101F90[], D_80100200[];
extern s32 D_800969AC;
extern u32 D_8007F970, D_8007F9AC, D_8007F9A8, D_8007F96C;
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

void func_8004976C(void)
{
    LOCAL(u32 *, context, "$4") = D_80106000;
    LOCAL(u32 *, object, "$16");
    LOCAL(u32, origin, "$17");
    LOCAL(u32, index, "$5");
    LOCAL(u32, bit, "$4");
    LOCAL(u32, mask, "$2");
    LOCAL(u32, flags, "$3");
    LOCAL(u32, clear, "$4");
    LOCAL(float, progress, "$f20");
    LOCAL(float, term, "$f0");
    LOCAL(float, factor, "$f2");
    LOCAL(u32 *, word, "$3");
    LOCAL(u32 *, base, "$2");
    LOCAL(u32, coordinate, "$4");
    LOCAL(u32, converted, "$2");
    float value;
    object = (u32 *)(unsigned long)context[5];
    object[5] &= ~D_8007F9A8;
    index = ((u16 *)object)[14];
    flags = context[6];
    bit = index & 31;
    D_80100200[index] = flags;
    object[16] = flags;
    if ((s32)bit > 0) bit = 1U << bit;
    else bit = (u32)(1 >> bit);
    index >>= 5;
    KEEP(index);
    base = D_80101F90;
    KEEP(base);
    flags = index << 2;
    KEEP(flags);
    word = (u32 *)(flags + (unsigned long)base);
    KEEP(word);
    *word |= bit;
    origin = object[15];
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
        term = 11930465.0f;
        FLOAT_WAIT(term, "nop\n\tnop");
        term = progress * term;
        ((float *)base)[6] = progress;
        value = term;
        converted = func_8002837C(&value);
        term = 90.0f;
        FLOAT_WAIT(term, "nop");
#ifndef OFFROAD_HOST_TEST
        __asm__("nop" : "=r"(converted)
                : "0"(converted) : "$4");
#endif
        coordinate = origin - converted;
        object[15] = coordinate;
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
