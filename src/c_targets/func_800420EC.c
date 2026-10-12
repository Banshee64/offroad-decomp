/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float m[3][4];
} Matrix34;

/* Copy a 3x4 matrix. */
void func_800420EC(Matrix34 *dst, Matrix34 *src)
{
    *dst = *src;
}
