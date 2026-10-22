/* Parked non-matching draft (2026-10-18): asm_diff 430 (from 3611). The
 * matrix walk is one pointer stepped +4/+1/+1 with the accesses in between,
 * t carries the product and becomes the z result, arg4 is copied to a local
 * (`d`) for the s3/s4 order, and the matrix pointer load is written in both
 * arms of the flags test (that gives retail's block boundary before the
 * D_8010337C load). Left: the partial products v/w come out f4/f6 swapped
 * in local-alloc for every role split tried, and the stack argument stores
 * are scheduled before the a2/a3 moves.
 * 2026-10-22 (pass 28): 17 -> 11. Loading the last call argument into a
 * local just before the call puts the two stack-argument stores after the
 * float arithmetic, as in retail; v/w swapped roles in the products.
 * Left: the partial products' f4/f6 split and the obj+0x30 load scheduled
 * before the D_80097158 load.
 * 2026-10-23 (pass 30): 11 -> 9. Both arms also load dx = D_8010337C and
 * dz = D_80097158 before `goto draw` (cross-jumped into one copy), so
 * sched1 keeps retail's load order at draw. Left: the partial products.
 * Retail issues B = dx * mtx[0] right after its load. Here sched1 hoists
 * that load (into f4), so B lands in f8. All 108 v/w/u role assignments
 * and a 60-step order climb stay at 9.
 * 2026-10-22 (pass 32): 9 -> 6 (masked 0). The rotation now follows the
 * func_8003FE94 order: dx*m[1], dz*m[9], dx*m[0] issued before the first
 * sum, then the second-row sum goes into w (`w += v; v = dx * mtx[-4];
 * x += w; w = dz * mtx[4]; w += v;`). Left: the second-half temporaries
 * come out f4/f6 swapped. Every partition of the seven products/sums over
 * up to seven variables with both operand orders (1,288 files), every
 * dependency-valid statement order of the block (934) and every declaration
 * order stay at 6 or worse. */
/* kmc-flags: -g */
#include "offroad_types.h"

extern float *D_8007F8A8;
extern s32 D_800963BC;
extern float D_80097158;
extern float D_8010337C;
extern void func_800433A4(void *, float *);
extern void func_80041FEC(void *, float *);
extern float func_80042A30(float);
extern void func_8003F5CC(float, float, void *, s32, s32, u8 *, s32);

void func_8003F464(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, u8 *obj, s32 flags)
{
    void *m;
    float dx, dz, t, x, z, c, w, v;
    float *p;
    float *mtx;
    s32 any;
    s32 d;
    s32 e;
    float *cur;

    d = arg4;
    any = D_800963BC;
    any |= *(s32 *)(obj + 0x44);
    cur = D_8007F8A8;
    if (!(flags & 0x10)) {
        if (any != 0) {
            m = obj + 0x3C;
            func_800433A4(m, cur);
            mtx = D_8007F8A8;
            dx = D_8010337C;
            dz = D_80097158;
            goto draw;
        }
    }
    m = *(void **)(obj + 0x40);
    func_80041FEC(m, cur);
    mtx = D_8007F8A8;
    dx = D_8010337C;
    dz = D_80097158;
draw:
    dx = *(float *)(obj + 0x30) - dx;
    dz = *(float *)(obj + 0x38) - dz;
    c = func_80042A30(mtx[5]);
    v = dx * mtx[1];
    t = dz * mtx[9];
    w = dx * mtx[0];
    mtx += 4;
    t += v;
    v = dz * mtx[4];
    t *= c;
    x = t * *mtx++;
    z = t * mtx[1];
    mtx++;
    w += v;
    v = dx * mtx[-4];
    x += w;
    w = dz * mtx[4];
    w += v;
    z += w;
    e = *(s32 *)(obj + 0x54);
    func_8003F5CC(x, z, m, arg3, d, obj, e);
}
