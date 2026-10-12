#include "offroad_scheduler_matching.h"

typedef struct {
    float axis, action_a, action_b;
    int selection;
} InputState;

extern volatile u32 D_800903D0[], D_801021FC[], D_8006D000[], D_800903BC[];
extern volatile u32 D_80097120[];
extern volatile int D_80102210, D_8006D008, D_8006EC20, D_80101B28;
extern volatile int D_80105D98[];
extern volatile InputState D_80103A68[];
extern u32 D_8006D06C[];
extern u8 D_80103338[][10], D_8010334C[][10];
extern u32 func_8004D910(volatile u32 *);
extern void func_80011748(volatile u32 *, int, u8 (*)[10]);
extern void func_80019EF0(int);

/* Hardware shifts use the low five count bits, even for malformed table bytes. */
#ifdef OFFROAD_HOST_TEST
#define MAPPED_BIT(row, column) (one << ((row)[column] & 31))
#else
/* Keep the hardware's modulo-32 shift defined even for all-byte table values. */
#define MAPPED_BIT(row, column) ({ \
    u32 mask; \
    __asm__("sllv %0,%1,%2" : "=r"(mask) : "r"(one), "r"((u32)(row)[column])); \
    mask; })
#endif

void func_800111EC(void) {
    u8 (*rows)[10];
    int index;
#ifdef OFFROAD_HOST_TEST
    u32 one;
#else
    register u32 one __asm__("$22");
#endif
    u32 reset;
    int mode;
    u32 first = func_8004D910(&D_800903D0[1]);
    D_801021FC[1] = 0;
    reset = D_801021FC[1];
    mode = D_80102210;
    D_800903D0[0] = first;
    D_801021FC[0] = reset;
    if (mode != 3 || !(D_8006D008 & 1) || D_8006EC20)
        rows = D_8010334C;
    else
        rows = D_80103338;
    one = 1;
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=r"(one) : "0"(one));
#endif
    for (index = 0; index < 2; index++) {
        func_80011748(D_800903D0, index, rows);
        if (D_800903D0[index] & MAPPED_BIT(rows[index], 2)) {
            D_801021FC[index] |= 0x20;
            D_80103A68[index].action_a = 1.0f;
        } else {
            D_80103A68[index].action_a = 0.0f;
        }
        if (D_800903D0[index] & MAPPED_BIT(rows[index], 3)) {
            D_801021FC[index] |= 0x10000;
            D_80103A68[index].action_b = 1.0f;
        } else {
            D_80103A68[index].action_b = 0.0f;
        }
        if (D_800903D0[index] & MAPPED_BIT(rows[index], 4))
            D_801021FC[index] |= 0x08000000;
        else if (D_800903D0[index] & MAPPED_BIT(rows[index], 5))
            D_801021FC[index] |= 0x10000000;
        if (D_800903D0[index] & MAPPED_BIT(rows[index], 7)) {
            if (!(D_8006D000[index] & 0x00700000)) {
                switch (D_80097120[index]) {
                case 0x00100000: D_80097120[index] = 0x00200000; break;
                case 0x00200000: D_80097120[index] = 0x00400000; break;
                case 0x00400000: D_80097120[index] = 0x00100000; break;
                default: D_80097120[index] = 0x00100000; break;
                }
            }
            D_801021FC[index] |= D_80097120[index];
        }
        if (D_800903D0[index] & 0x800) D_801021FC[index] |= 4;
        if (D_800903D0[index] & MAPPED_BIT(rows[index], 6))
            D_801021FC[index] |= 0x40000000;
        if (D_800903D0[index] & MAPPED_BIT(rows[index], 8))
            D_801021FC[index] |= 0x20000;
        if (D_800903D0[index] & MAPPED_BIT(rows[index], 9))
            D_801021FC[index] |= 0x20000000;

        /* Edge history is captured BEFORE selection-derived flags are added. */
        D_800903BC[index] = D_801021FC[index] ^
                          (D_8006D000[index] & D_801021FC[index]);
        D_8006D000[index] = D_801021FC[index];
        if (!D_8006EC20) {
            if ((D_800903BC[index] & 0x40000000) && D_80102210 == 3 &&
                (D_8006D008 & 1) && D_80101B28)
                func_80019EF0(index);
            if (!D_80105D98[index]) continue;
            if (D_800903BC[index] & 0x08000000) {
                if (D_80103A68[index].selection < 4) {
                    D_80103A68[index].selection++;
                    (void)D_80103A68[index].selection;
                }
            } else if (D_800903BC[index] & 0x10000000) {
                if (D_80103A68[index].selection >= 2) {
                    D_80103A68[index].selection--;
                    (void)D_80103A68[index].selection;
                }
            } else if (!D_80103A68[index].selection) {
                D_80103A68[index].selection = 1;
            }
        }
        if (D_80105D98[index] && D_80103A68[index].selection >= 0)
            D_801021FC[index] |= D_8006D06C[D_80103A68[index].selection];
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
