/* kmc-flags: -g */
#include "offroad_types.h"

extern int D_8006D0A0;
extern float *D_80100100;
extern float D_8012C210[], D_80106798[];
extern float D_800970F0[3][4];

/* Mix the first/third components of three rows using indexed coefficients. */
void func_80012F90(void) {
    int index = D_8006D0A0;
    float *matrix = D_80100100;
    float *a = &D_8012C210[index];
    float *b = &D_80106798[index];
    D_800970F0[0][0] = matrix[3] * *a - matrix[5] * *b;
    D_800970F0[0][1] = matrix[4];
    D_800970F0[0][2] = matrix[3] * *b + matrix[5] * *a;
    D_800970F0[1][0] = matrix[7] * *a - matrix[9] * *b;
    D_800970F0[1][1] = matrix[8];
    D_800970F0[1][2] = matrix[7] * *b + matrix[9] * *a;
    D_800970F0[2][0] = matrix[11] * *a - matrix[13] * *b;
    D_800970F0[2][1] = matrix[12];
    D_800970F0[2][2] = matrix[11] * *b + matrix[13] * *a;
}
