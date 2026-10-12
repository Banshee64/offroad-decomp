#include "offroad_scheduler_matching.h"

extern signed char D_8010398A[][6];
extern u8 D_80096134[];
extern int D_8006D9B4[];
extern float D_8006D054[], D_8006D014[];
extern volatile float D_80103A68[][4];
extern u32 D_801021FC[];
extern int D_80322C70, D_8006EC20;

#ifdef OFFROAD_HOST_TEST
#define INPUT_BYTE(index, axis) D_8010398A[index][axis]
#else
/* KMC otherwise expands volatile signed-byte loads into unsigned loads/shifts. */
#define INPUT_BYTE(index, axis) ({ \
    __asm__ volatile("" : : : "memory"); (int)D_8010398A[index][axis]; })
#endif

/* Names describe observed operations; gameplay roles remain unconfirmed. */
void func_80011748(u32 *words, int index, u8 rows[][10]) {
    int magnitude, other, threshold;
    if (words[index] & ((1u << (rows[index][0] & 31)) |
                        (1u << (rows[index][1] & 31)))) {
        magnitude = INPUT_BYTE(index, 0);
        threshold = D_80096134[index];
        if (magnitude < 0) magnitude = -magnitude;
        if (magnitude > 75 - threshold) magnitude = 75;
        D_80103A68[index][0] = D_8006D054[D_8006D9B4[index]] *
                              D_8006D014[magnitude / 5];
        if (D_80103A68[index][0] > 1.0f) D_80103A68[index][0] = 1.0f;
        if (INPUT_BYTE(index, 0) < 0)
            D_80103A68[index][0] = -D_80103A68[index][0];
    } else {
        D_80103A68[index][0] = 0.0f;
    }
    if ((D_80322C70 == 10) | (D_80322C70 == 8) || D_8006EC20 || D_80322C70 == 5) {
        magnitude = INPUT_BYTE(index, 0);
        other = INPUT_BYTE(index, 1);
        if (magnitude < 0) magnitude = -magnitude;
        if (other < 0) other = -other;
        if (magnitude >= other) {
            other = INPUT_BYTE(index, 0);
            if (other < -25) D_801021FC[index] |= 0x00800000;
            else if (other > 25) D_801021FC[index] |= 0x01000000;
        } else {
            other = INPUT_BYTE(index, 1);
            if (other < -25) D_801021FC[index] |= 0x02000000;
            else if (other > 25) D_801021FC[index] |= 0x04000000;
        }
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
