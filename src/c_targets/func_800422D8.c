#include "offroad_types.h"

extern float *D_8007F668;

#ifdef OFFROAD_HOST_TEST
#define SCALAR_REG(type, name, reg) type name
#define SCALAR_BIND(value) ((void)0)
#define SCALAR_HAZARD(value) ((void)0)
#else
#define SCALAR_REG(type, name, reg) register type name __asm__(reg)
#define SCALAR_BIND(value) __asm__ volatile("" : "=r"(value) : "0"(value) : "memory")
#define SCALAR_HAZARD(value) __asm__ volatile("nop" : "=f"(value) : "0"(value))
#endif

/* Scalar quarter-sine interpolation, preserving the overlapping fraction bit. */
float func_800422D8(s32 incomingPhase) {
    SCALAR_REG(s32, index, "$4") = incomingPhase;
    SCALAR_REG(s32, offset, "$2");
    SCALAR_REG(u32, sign, "$3");
    SCALAR_REG(float *, table, "$5");
    SCALAR_REG(float, fraction, "$f4");
    SCALAR_REG(float, base, "$f2");
    SCALAR_REG(float, next, "$f0");
    offset = index & 0x1ffff;
    fraction = (float)offset;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "f"(fraction) : "memory");
#endif
    table = D_8007F668;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(index) : "0"(index), "r"(table));
#endif
    sign = (u32)index & 0x80000000;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(sign) : "0"(sign), "r"(table));
#endif
    next = 0.000007629452738910914f;
    SCALAR_HAZARD(next);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(index) : "0"(index), "f"(next));
#endif
    offset = (u32)index << 1;
    SCALAR_BIND(offset);
    index = offset >> 17;
    SCALAR_BIND(index);
    fraction *= next;
    if (sign) {
        if (index >= 0) {
            offset = index * 4;
            SCALAR_BIND(offset);
            table = (float *)((u8 *)table + offset);
            SCALAR_BIND(table);
            base = table[0];
            next = table[1];
        } else {
            offset = index * 4;
            SCALAR_BIND(offset);
            table = (float *)((u8 *)table - offset);
            SCALAR_BIND(table);
            base = table[0];
            next = table[-1];
        }
        return (base - next) * fraction - base;
    } else {
        if (index >= 0) {
            offset = index * 4;
            SCALAR_BIND(offset);
            table = (float *)((u8 *)table + offset);
            SCALAR_BIND(table);
            base = table[0];
            next = table[1];
        } else {
            offset = index * 4;
            SCALAR_BIND(offset);
            table = (float *)((u8 *)table - offset);
            SCALAR_BIND(table);
            base = table[0];
            next = table[-1];
        }
        return (next - base) * fraction + base;
    }
}
