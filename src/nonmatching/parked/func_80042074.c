/* Parked non-matching draft (2026-10-12): asm_diff penalty 930.
 * See notes/cmatch/m2c-g-sweep-20261012.md for what is known. */
/* kmc-flags: -g */
#include "offroad_types.h"

/* For each of three columns i, accumulate a[n] * b[k * 4 + i] into out[n]
   over the nine (j, k) pairs (n = j * 3 + k). No references found. */
void func_80042074(float *a, float *b, float *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 3; i++) {
        float *pa = a;
        float *po = out;

        for (j = 0; j < 3; j++) {
            float *pb = &b[i];

            for (k = 0; k < 3; k++) {
                *po += *pa * *pb;
                pa++;
                pb += 4;
                po++;
            }
        }
    }
}
