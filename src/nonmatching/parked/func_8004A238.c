/* Parked non-matching draft (2026-10-20, kscore 132 of 138 lines; the loop
 * alone is 61 of 68). Findings:
 * - Rows 0 and 1 store partial products to the output and reload them:
 *   the products go into a few reused float temporaries, and once the
 *   temporary holding the stored value is reassigned CSE has no register
 *   for it and reloads the output (flow would otherwise delete the
 *   overwritten store). Row 2's products are computed before the y test.
 * - Retail allocates the row 0/1 temporaries (block-local) before x, y, z,
 *   so x/y/z land in f10-f14; giving row 2 its own temporaries is needed.
 * Left: the corner fill uses two interleaved pointer chains (stride 8) and
 *   the loop continues from that pointer (p -= 22 words + 8 in a register);
 *   no source shape tried reproduces the chains.
 * 2026-10-27 (pass 42): kscore 132 -> 145 raw but 113 -> 92 with registers
 * masked. The corner fill is three `*p++` stores and then ten pairs through a
 * second pointer (`q = p + 1; *p = a; p += 2; *q = b; q += 2;`), which gives
 * retail's two interleaved stride-8 chains; the last value is `*p = z1` and
 * the loop starts from `p = q - 24` (CSE folds the final q += 2, giving
 * retail's `addiu v0,v0,-88`). Semtest: 3,000 seeds identical to the
 * pass-20 draft (buffers, outputs and returned pointer). Left: the float
 * registers of x0..z1 (retail f8/f6/f4/f12/f14/f10), retail's
 * `addu v0,v1,zero; addiu v0,v0,4` for q, and the loop, where retail keeps
 * 8 in a3 for `p += 2` and the second `m += 2` (the first uses an
 * immediate) and walks m from its own lui/addiu without constant folding. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x3C];
    s32 angles[6];
    float *bounds;
} Obj;

extern void func_800433A4(s32 *, float *);
extern float D_800969C0[12];
extern float D_800FE110[24];
extern float D_801039B8[24];
extern float D_8006EDC0;

/* Transform the eight corners of the object's bounding box by its rotation
   and return the transformed corner with the lowest y. */
float *func_8004A238(Obj *obj)
{
    float *b;
    float *p;
    float *m;
    float *o;
    float *best;
    float *q;
    float lo;
    float x, y, z;
    float x0, y0, z0, x1, y1, z1;
    float ta, tb, tc, td;
    s32 i;

    func_800433A4(obj->angles, D_800969C0);
    b = obj->bounds;
    x0 = b[1];
    z0 = b[3];
    y0 = b[2];
    p = D_800FE110;
    *p++ = x0;
    x1 = b[4];
    *p++ = y0;
    y1 = b[5];
    *p++ = z0;
    z1 = b[6];
    q = p + 1;
    *p = x1;
    p += 2;
    *q = y0;
    q += 2;
    *p = z0;
    p += 2;
    *q = x1;
    q += 2;
    *p = y0;
    p += 2;
    *q = z1;
    q += 2;
    *p = x0;
    p += 2;
    *q = y0;
    q += 2;
    *p = z1;
    p += 2;
    *q = x0;
    q += 2;
    *p = y1;
    p += 2;
    *q = z0;
    q += 2;
    *p = x1;
    p += 2;
    *q = y1;
    q += 2;
    *p = z0;
    p += 2;
    *q = x1;
    q += 2;
    *p = y1;
    p += 2;
    *q = z1;
    q += 2;
    *p = x0;
    p += 2;
    *q = y1;
    q += 2;
    *p = z1;
    p = q - 24;
    best = o = D_801039B8;
    lo = D_8006EDC0;
    for (i = 7; i >= 0; i--) {
        m = D_800969C0;
        x = p[0];
        y = p[1];
        p += 2;
        z = *p++;
        ta = *m++ * x;
        *o = ta;
        tb = *m++ * y + *o;
        tc = *m++ * z;
        *o = tc;
        m++;
        ta = *m++ * x;
        tc = *m++ * y;
        *o = tb + *o;
        o++;
        *o = ta;
        td = *m++ * z;
        *o = td + tc + *o;
        m++;
        tb = *m++ * x;
        tc = *m++ * y;
        ta = *m * z;
        if (*o < lo) {
            lo = *o;
            best = o + 1;
        }
        o++;
        *o = tb + tc + ta;
        o++;
    }
    return best - 2;
}
