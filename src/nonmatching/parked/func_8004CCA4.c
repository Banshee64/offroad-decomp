/* Parked non-matching draft (2026-10-12): asm_diff penalty 1930, size differs.
 * 2026-10-22 (pass 32): kscore 61 -> 33 (masked 26 -> 7).
 * - The function returns the stored int (its caller func_80045020 uses the
 *   result): `return object[slot + 10] = ...;` gives retail's mfc1 v0 / sw
 *   tail instead of a swc1 store.
 * - px is reused for the unscaled third row (`px = x; x *= K;`), the sign
 *   test reads px: a multiply-set px is not local, so it is not tied into
 *   the c1 product and global-alloc gives it a high FP register; the copy is
 *   retail's mov.s.
 * - sum is accumulated (`sum = x * x; sum += a * a; sum += c * c;`).
 * Left: FP registers (px f18/py f16/pz f10 here, retail f16/f14/f12), and
 *   one scheduling row. Statement orders, declaration orders and 28 role
 *   assignments (py/pz reuse) do not move it. */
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
    float a;
    float c;
    float x;
    float y;
    float z;
    float sign;
    float sum;
    py = ((float *)object)[13];
    pz = ((float *)object)[14];
    m = D_80100100;
    px = ((float *)object)[12];
    a = px * m[3] + py * m[4] + pz * m[5] + m[6];
    x = px * m[11] + py * m[12] + pz * m[13] + m[14];
    c = px * m[7] + py * m[8] + pz * m[9] + m[10];
    px = x;
    x *= D_8007F94C;
    sum = x * x;
    c *= D_8007F94C;
    a *= D_8007F94C;
    sum += a * a;
    sum += c * c;

    sign = 1.0f;
    if (px < 0.0f) {
        sign = -1.0f;
    }
    return object[slot + 10] = (s32)(sum * sign);
}
