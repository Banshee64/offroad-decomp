#include "offroad_scheduler_matching.h"

extern float *D_8007F668;

#ifdef OFFROAD_HOST_TEST
#define LOOKUP_REG(type, name, reg) type name
#define LOOKUP_HAZARD(value) ((void)0)
#define LOOKUP_MEMORY() ((void)0)
#define LOOKUP_INDEX(value) ((void)0)
#define LOOKUP_REVERSE_ORDER() ((void)0)
#define LOOKUP_TABLE_ORDER() ((void)0)
#define LOOKUP_PRODUCT_ORDER() ((void)0)
#else
#define LOOKUP_REG(type, name, reg) register type name __asm__(reg)
#define LOOKUP_HAZARD(value) __asm__ volatile("nop" : "=f"(value) : "0"(value))
#define LOOKUP_MEMORY() __asm__ volatile("" : : : "memory")
#define LOOKUP_INDEX(value) __asm__ volatile("" : "=r"(value) : "0"(value) : "memory")
#define LOOKUP_REVERSE_ORDER() \
    __asm__ volatile("" : "=r"(index), "=r"(offset) \
                     : "0"(index), "1"(offset), "r"(reverse) : "$2")
#define LOOKUP_TABLE_ORDER() \
    __asm__ volatile("" : "=r"(table) : "0"(table), "f"(next))
#define LOOKUP_PRODUCT_ORDER() \
    __asm__ volatile("" : "=r"(offset) : "0"(offset), "f"(next))
#endif

/* Quarter-sine interpolation: return the sine-like value, store its companion.
 * Retail deliberately overlaps the index and fraction at phase bit 16. */
float func_8004239C(s32 incomingPhase, float *companion) {
    LOOKUP_REG(s32, index, "$4") = incomingPhase;
    LOOKUP_REG(s32, masked, "$2");
    LOOKUP_REG(u32, sign, "$3");
    LOOKUP_REG(s32, offset, "$3");
    LOOKUP_REG(float *, table, "$7");
    LOOKUP_REG(float *, reverse, "$6");
    LOOKUP_REG(float, fraction, "$f4");
    LOOKUP_REG(float, first, "$f2");
    LOOKUP_REG(float, next, "$f0");
    masked = index & 0x1ffff;
    fraction = (float)masked;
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
    LOOKUP_HAZARD(next);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(index) : "0"(index), "f"(next));
#endif
    masked = (u32)index << 1;
    LOOKUP_INDEX(masked);
    index = masked >> 17;
    LOOKUP_INDEX(index);
    fraction *= next;
    LOOKUP_MEMORY();
    if (sign) {
        if (index >= 0) {
            offset = index * 4;
            reverse = D_8007F668;
            LOOKUP_REVERSE_ORDER();
            index = 0x3fff - index;
            LOOKUP_INDEX(index);
            masked = index * 4;
            LOOKUP_INDEX(masked);
            reverse = (float *)((u8 *)reverse + masked);
            LOOKUP_INDEX(reverse);
            first = reverse[0];
            next = reverse[-1];
            next = first - next;
            LOOKUP_HAZARD(next);
            next *= fraction;
            LOOKUP_PRODUCT_ORDER();
            table = (float *)((u8 *)table + offset);
            LOOKUP_TABLE_ORDER();
            next -= first;
            first = table[0];
            *companion = next;
            next = table[1];
        } else {
            index = -index;
            LOOKUP_INDEX(index);
            reverse = D_8007F668;
            offset = index * 4;
            LOOKUP_REVERSE_ORDER();
            index = 0x3fff - index;
            LOOKUP_INDEX(index);
            masked = index * 4;
            LOOKUP_INDEX(masked);
            reverse = (float *)((u8 *)reverse + masked);
            LOOKUP_INDEX(reverse);
            first = reverse[0];
            next = reverse[1];
            next -= first;
            LOOKUP_HAZARD(next);
            next *= fraction;
            LOOKUP_PRODUCT_ORDER();
            table = (float *)((u8 *)table + offset);
            LOOKUP_TABLE_ORDER();
            next += first;
            first = table[0];
            *companion = next;
            next = table[-1];
        }
        return (first - next) * fraction - first;
    } else {
        if (index >= 0) {
            offset = index * 4;
            reverse = D_8007F668;
            LOOKUP_REVERSE_ORDER();
            index = 0x3fff - index;
            LOOKUP_INDEX(index);
            masked = index * 4;
            LOOKUP_INDEX(masked);
            reverse = (float *)((u8 *)reverse + masked);
            LOOKUP_INDEX(reverse);
            first = reverse[0];
            next = reverse[-1];
            next -= first;
            LOOKUP_HAZARD(next);
            next *= fraction;
            LOOKUP_PRODUCT_ORDER();
            table = (float *)((u8 *)table + offset);
            LOOKUP_TABLE_ORDER();
            next += first;
            first = table[0];
            *companion = next;
            next = table[1];
        } else {
            index = -index;
            LOOKUP_INDEX(index);
            reverse = D_8007F668;
            offset = index * 4;
            LOOKUP_REVERSE_ORDER();
            index = 0x3fff - index;
            LOOKUP_INDEX(index);
            masked = index * 4;
            LOOKUP_INDEX(masked);
            reverse = (float *)((u8 *)reverse + masked);
            LOOKUP_INDEX(reverse);
            first = reverse[0];
            next = reverse[1];
            next = first - next;
            LOOKUP_HAZARD(next);
            next *= fraction;
            LOOKUP_PRODUCT_ORDER();
            table = (float *)((u8 *)table + offset);
            LOOKUP_TABLE_ORDER();
            next -= first;
            first = table[0];
            *companion = next;
            next = table[-1];
        }
        return first + (next - first) * fraction;
    }
}
