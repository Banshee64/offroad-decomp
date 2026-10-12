#include "offroad_scheduler_matching.h"

extern int D_8006D0A0;
extern float *D_80100100;
extern float D_8012C210[], D_80106798[];
extern volatile float D_800970F0, D_800970F4, D_800970F8;
extern volatile float D_80097100, D_80097104, D_80097108;
extern volatile float D_80097110, D_80097114, D_80097118;

/* Mix the first/third components of three rows using indexed coefficients. */
void func_80012F90(void) {
    int index = D_8006D0A0;
    float *matrix = D_80100100;
    float *a = &D_8012C210[index];
    float *b = &D_80106798[index];
    D_800970F0 = matrix[3] * *a - matrix[5] * *b;
    __asm__ volatile("" : : : "memory");
    D_800970F4 = matrix[4];
    __asm__ volatile("" : : : "memory");
    D_800970F8 = matrix[3] * *b + matrix[5] * *a;
    D_80097100 = matrix[7] * *a - matrix[9] * *b;
    __asm__ volatile("" : : : "memory");
    D_80097104 = matrix[8];
    __asm__ volatile("" : : : "memory");
    D_80097108 = matrix[7] * *b + matrix[9] * *a;
    D_80097110 = matrix[11] * *a - matrix[13] * *b;
    __asm__ volatile("" : : : "memory");
    D_80097114 = matrix[12];
    __asm__ volatile("" : : : "memory");
    D_80097118 = matrix[11] * *b + matrix[13] * *a;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
