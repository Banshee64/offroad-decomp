/* kmc-flags: -g */
#include "offroad_types.h"

/* For each of three columns i, accumulate a[n] * b[k * 4 + i] into out[n]
   over the nine (j, k) pairs (n = j * 3 + k). No references found.
   `bi = b; bi += i;` keeps loop.c from strength-reducing the column
   pointer: retail recomputes b + i * 4 at the top of every column. */
void func_80042074(float *a, float *b, float *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 3; i++) {
        float *pa = a;
        float *bi;
        float *po;

        bi = b;
        bi += i;
        po = out;
        for (j = 0; j < 3; j++) {
            float *pb = bi;

            for (k = 0; k < 3; k++) {
                *po += *pa * *pb;
                pa++;
                pb += 4;
                po++;
            }
        }
    }
}
