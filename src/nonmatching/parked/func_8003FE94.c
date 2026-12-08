/* kmc-flags: -g */
/* Parked non-matching draft (2026-10-21): kscore 10 of 347 lines. Twin of
 * func_8003F5CC (matched) with a front part that rotates the probe into the
 * body frame (flags bit 0 clear) and a different bounds/cell test. Notes:
 * - The surface pointer is the matrix walker plus the cell offset; on the
 *   flags-bit-0 path it is never initialised in retail (original bug).
 * - The D_800963BC flag shares `outside`; `if (flags & 0x10) A; else if
 *   (flag) B; else A;` gives the retail branches (a plain && is folded to
 *   a branch-free AND because both operands are simple).
 * - The rotation's first product shares one temporary with the first
 *   branch's middle normal component (`pz` here) so it lands in f8.
 * Left: (1) retail allocates n before p (s1/s2); that needs one more
 * reference to n, which `n = n * 12` gives but then the product is held in
 * s1 instead of v0; (2) with the shared temporary the bounds-test pz must be
 * its own variable (f4), but splitting it raises the temporary's priority
 * above `a` (refs*log2/live length: 12/33 vs 30/113) and swaps f6/f8
 * everywhere; (3) the load order of D_8007F8A8/D_8010337C at the rotation.
 * 2026-10-23 (pass 30): 10 -> 4. Each arm of the call chain loads
 * m = D_8007F8A8; base = D_8010337C; dz = D_80097158; itself. jump2
 * cross-jumps the three copies into one before the join label. sched1 then
 * sees separate blocks and keeps retail's order: it no longer slots the
 * D_80097158 load between the body->x load and its sub.s. Left: the n
 * vs p priority (global.c floor_log2(refs)*refs/live: n 15/94 with the
 * twin's `D_800949FC = n * 12;`, p 30/181; n needs one more ref or a
 * shorter life; live lengths come from sched1, so source moves do not
 * change them) and pz in f8 vs retail f4.
 * 2026-10-22 (pass 32): 4 -> 2 (masked 0) with `n = n * 12; D_800949FC = n;`
 * (n gets the 17 references it needs to outrank p: global.c priority
 * floor_log2(refs)*refs/live, n 17/100 = 0.68 vs p 30/181 = 0.66; with
 * `D_800949FC = n * 12` n has 15 refs and loses). Left: retail keeps the
 * product in v0 instead of n's s1. Splitting n, moving the bounds load,
 * a separate output-normal pointer and sign-bit test forms all lose.
 * 2026-12-07 (pass 54): with the twins' `D_800949FC = (n * 3) << 2` (same
 * RTL as `n * 12`) and the second bounds test written
 * `if ((n = outside) == 0)` (or `n = !outside; if (n)`), the function is
 * EXACT: that adds the one ref n needs. The stored value is dead (n is
 * reassigned from p[7] before any read) and leaves no trace in retail, so
 * it is the banned dead-embedded-assignment steering; kept parked by user
 * ruling. A natural source of the extra n reference is still unknown.
 * 2026-12-08 (pass 55): `n = D_800963BC; outside = n;` at entry and
 * `n = outside | body->unk44; outside = n;` are exact too, but are the same
 * kind of traceless copy. `n = body->unk44; outside |= n;` gives 6 words. */
#include "offroad_types.h"

typedef signed char s8;

typedef struct {
    u8 unk0[0x14];
    u32 flags;
    u8 unk18[0x30 - 0x18];
    float x;
    float y;
    float z;
    s32 angles[1];
    s32 unk40;
    s32 unk44;
    u8 unk48[0x54 - 0x48];
    float *bounds;
} Body;

typedef struct {
    u8 unk0[0xC];
    s16 index;
} Surface;

extern float D_8012C1F4[3];
extern float D_8012C1F8;
extern s32 D_800949FC;
extern s32 D_800963BC;
extern s32 D_8012C334;
extern float *D_80096990;
extern float *D_8012C340;
extern float *D_8007F87C;
extern float *D_8007F8A8;
extern Surface *D_80096364;
extern float *D_80096A80;
extern float D_8010337C;
extern float D_80097158;
extern void func_800433A4(s32 *, float *);
extern void func_80041FEC(s32);
extern void func_80040404(float *);
extern float func_80042A30(float);

/* Sibling of func_8003F5CC for bodies flagged 8 (see func_8003EE58). */
float func_8003FE94(float x, float z, Body *body, s32 key, s32 arg4, s32 flags)
{
    s32 outside;
    s32 n;
    float *level;
    float *m;
    float *r;
    float *cam;
    float *out;
    float *p;
    float base;
    float c;
    float pz;
    float bz;
    float dx;
    float dz;
    float xlo;
    float a, b;

    outside = D_800963BC;
    D_8010337C = x;
    D_80097158 = z;
    n = flags;
    if (n & 1) {
        x = body->x - x;
        z = body->z - z;
        p = body->bounds;
    } else {
        outside |= body->unk44;
        n = body->angles[0];
        level = D_8007F8A8;
        if (flags & 0x10) {
            func_80041FEC(body->unk40);
            m = D_8007F8A8;
            base = D_8010337C;
            dz = D_80097158;
        } else if (outside != 0) {
            func_800433A4(body->angles, level);
            m = D_8007F8A8;
            base = D_8010337C;
            dz = D_80097158;
        } else {
            func_80041FEC(body->unk40);
            m = D_8007F8A8;
            base = D_8010337C;
            dz = D_80097158;
        }
        base = body->x - base;
        dz = body->z - dz;
        c = func_80042A30(m[5]);
        pz = base * m[1];
        dx = dz * m[9];
        a = base * m[0];
        m += 4;
        dx += pz;
        pz = dz * m[4];
        dx *= c;
        x = dx * *m++;
        z = dx * m[1];
        m++;
        pz += a;
        a = base * m[-4];
        x += pz;
        pz = dz * m[4];
        pz += a;
        z += pz;
        p = body->bounds;
    }
    outside = 0;
    xlo = p[1] + x;
    bz = p[3] + z;
    if (!(xlo > 0.0f)) {
        a = p[4] + x;
        if (a < 0.0f) {
            outside = 1;
        }
        if (!(bz > 0.0f)) {
            if (n < 0) {
                outside = 1;
            }
            b = body->y;
            D_8012C1F4[0] = x;
            D_8012C1F8 = b;
            if (outside == 0) {
                D_8012C1F4[2] = z;
                n = ((s32 *)p)[7];
                n++;
                n = n * 12;
                D_800949FC = n;
                func_80040404(p);
                n = D_80096364->index;
                level = D_80096A80;
                n = D_800949FC + n * 4;
                if (D_8012C334 != 0) {
                    m = (float *)((s8 *)m + n);
                    n = body->flags;
                    p = D_80096990;
                    out = D_8012C340;
                    cam = D_8007F87C;
                    if (n & 1) {
                        base = level[1];
                        pz = ((s8 *)m)[2] * 0.0078125f;
                        base += D_8012C1F8;
                        c = ((s8 *)m)[3] * 0.0078125f;
                        p[0] = c;
                        c = ((s8 *)m)[1] * 0.0078125f;
                        p++;
                        p[0] = pz;
                        p[1] = c;
                        dx = cam[0];
                        dx += D_8010337C;
                        dz = cam[1];
                        dz += D_80097158;
                        out[1] = base;
                        out[0] = dx;
                        out[2] = dz;
                        dx = cam[0];
                        dz = cam[1];
                    } else {
                        z = m[0];
                        dx = m[1];
                        base = m[2];
                        r = D_8007F8A8;
                        a = z * *r++;
                        b = dx * *r++;
                        *p = a;
                        a = base * *r;
                        r += 2;
                        x = b + *p;
                        *p = a;
                        a = z * *r++;
                        b = dx * *r++;
                        x += *p;
                        *p = x;
                        x = base * *r;
                        p++;
                        r += 2;
                        z *= *r++;
                        *p = a;
                        a = dx * *r;
                        x += *p;
                        *p = x;
                        x = base * r[1];
                        p[1] = a;
                        x += a;
                        b += *p;
                        x += z;
                        p[1] = x;
                        *p = b;
                        z = cam[0];
                        dx = level[1];
                        level = D_8007F8A8;
                        z -= D_8012C1F4[0];
                        a = z * *level++;
                        b = dx * *level++;
                        base = cam[1];
                        base -= D_8012C1F4[2];
                        *out = a;
                        a = base * *level;
                        level += 2;
                        x = b + *out;
                        *out = a;
                        a = z * *level++;
                        x += *out;
                        b = dx * *level++;
                        *out = x;
                        x = base * *level;
                        level += 2;
                        out++;
                        z *= *level++;
                        *out = a;
                        a = dx * *level;
                        x += *out;
                        *out = x;
                        x = base * level[1];
                        dz = x + a;
                        base = b + *out;
                        out[1] = a;
                        base += body->y;
                        dz += z;
                        dx = *(out - 1);
                        *out = base;
                        dz += body->z;
                        dx += body->x;
                        *(out - 1) = dx;
                        out[1] = dz;
                        dx -= D_8010337C;
                        dz -= D_80097158;
                    }
                    c = func_80042A30(p[0]);
                    b = dx * p[-1];
                    x = dz * p[1];
                    x += b;
                    a = c * x;
                    return a + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}
