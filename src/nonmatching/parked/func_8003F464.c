/* Parked non-matching draft (2026-10-18): asm_diff 430 (from 3611). The
 * matrix walk is one pointer stepped +4/+1/+1 with the accesses in between,
 * t carries the product and becomes the z result, arg4 is copied to a local
 * (`d`) for the s3/s4 order, and the matrix pointer load is written in both
 * arms of the flags test (that gives retail's block boundary before the
 * D_8010337C load). Left: the partial products v/w come out f4/f6 swapped
 * in local-alloc for every role split tried, and the stack argument stores
 * are scheduled before the a2/a3 moves. */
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
    float dx, dz, t, x, c, w, v;
    float *p;
    float *mtx;
    s32 any;
    s32 d;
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
            goto draw;
        }
    }
    m = *(void **)(obj + 0x40);
    func_80041FEC(m, cur);
    mtx = D_8007F8A8;
draw:
    dx = D_8010337C;
    dz = D_80097158;
    dx = *(float *)(obj + 0x30) - dx;
    dz = *(float *)(obj + 0x38) - dz;
    c = func_80042A30(mtx[5]);
    v = dx * mtx[1];
    t = dz * mtx[9];
    t += v;
    t *= c;
    w = dx * mtx[0];
    mtx += 4;
    x = t * mtx[0];
    v = dz * mtx[4];
    v += w;
    x += v;
    mtx++;
    t *= mtx[1];
    mtx++;
    w = dx * mtx[-4];
    v = dz * mtx[4];
    v += w;
    t += v;
    func_8003F5CC(x, t, m, arg3, d, obj, *(s32 *)(obj + 0x54));
}
