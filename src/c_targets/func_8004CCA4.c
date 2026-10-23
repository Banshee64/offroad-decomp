/* Squared view-space distance of an object's position, signed by the side
 * of the view plane, stored in object word slot + 10 and returned (caller
 * func_80045020 uses the result). Matching notes:
 * - The y row and the sign share one variable: `y` is live across the
 *   branch, so it is not local, and local-alloc cannot tie the partial sum
 *   to it; (P + Q) + R then lands in R's register as in retail.
 * - y's row is summed in two statements (`y = P + Q + R; y += m[6];`), as is
 *   x's; z's is one expression.
 * - px is reused for the unscaled x row (`px = x;`), giving retail's mov.s;
 *   the sign test reads it.
 * - One sum expression; `sum *= y;` before the truncation.
 * - Returning the stored int gives the mfc1 v0 / sw tail. */
/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern float *D_80100100;
extern float D_8007F94C;

s32 func_8004CCA4(u32 *object, s32 slot)
{
    float *m;
    float px;
    float py;
    float pz;
    float x;
    float y;
    float z;
    float sum;

    py = ((float *)object)[13];
    pz = ((float *)object)[14];
    m = D_80100100;
    px = ((float *)object)[12];
    y = px * m[3] + py * m[4] + pz * m[5];
    y += m[6];
    x = px * m[11] + py * m[12] + pz * m[13];
    x += m[14];
    z = px * m[7] + py * m[8] + pz * m[9] + m[10];
    px = x;
    x *= D_8007F94C;
    y *= D_8007F94C;
    z *= D_8007F94C;
    sum = x * x + y * y + z * z;

    y = 1.0f;
    if (px < 0.0f) {
        y = -1.0f;
    }
    sum *= y;
    return object[slot + 10] = (s32)sum;
}
