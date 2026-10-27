/* Parked non-matching draft (2026-10-20, kscore 100 of 231 lines). Findings:
 * - The cell scan is a goto loop (a structured loop gets its constants
 *   hoisted into saved registers) and walks the grid header with one pointer
 *   that becomes the cell cursor (`p += 10; i = *p; p++; ...`).
 * - Retail keeps the area-index chain in the loop counter's register: one
 *   variable reused for the area pointer, index, record and cell base.
 * Left: retail computes the cached-cell distance from the incoming f12/f14
 *   (a second pseudo for x and z), the order of the stack-argument loads,
 *   and the radius pointer being loaded before the loop label and on the
 *   back edge.
 * 2026-10-22 (pass 29, fork): 100 -> 96 (masked 31 -> 28) with the loop
 *   test `dx * dx + dz * dz`; all 48 loop statement orders score the same.
 *   CSE's make_regs_eqv makes the longer-lived copy (f22) canonical, so no
 *   x copy, parameter write or inline helper gets retail's f12/f14 dx/dz.
 *   Retail also sets the call arguments (mov.s f14/f12) in the compare's
 *   block, around the bc1t.
 * 2026-10-22 (pass 34): 96 -> 95. Retail loads *hit in the distance-test block
 *   (before bc1t), so the source reads it into a temporary before the test.
 *   Unsolved: retail's f12/f14 operands (dx from the incoming f12, dz in f12
 *   in the loops) and the call-argument moves placed before bc1t. Our
 *   reading: CSE makes the long-lived x copy canonical (make_regs_eqv), so
 *   the parameter pseudo never survives to the subtraction, and the call's
 *   hard-register moves stay in the call block; no source shape found for
 *   either (argument copies, parameter reuse, compare-block copies).
 * 2026-10-26 (pass 38): 95 -> 49. The f12/f14 operands and the argument
 *   moves before bc1t are solved: the parameters x/z are the call-argument
 *   variables and ax/az (copies made at entry) carry the values. The
 *   cached test works on the parameters in place (`x -= cur->x; x *= x;
 *   ... x += z; if (!(r < x))`), and the loop sets `z = az; x = ax;` before
 *   the test. Because the parameters are set again in the loop, they
 *   outlive ax/az, so CSE keeps them canonical: the entry copies survive,
 *   the cached subtraction reads the incoming f12, and the loop copies stay
 *   in the compare block (retail's mov.s f14 / bc1t / mov.s f12 delay
 *   slot). Also: r = *rp first in the loop body with rp set before the
 *   ax/az reloads, the result reuses r (f4), and both exits load
 *   D_8012C21C before a shared `n |= *i; D_8015E5CC = saved;
 *   D_80096984 = n;` tail. Left: GPR choices (v0/v1/a0 for cell, hit,
 *   the D_8012C128/D_80097150 pointers) and dz in f2 instead of f12.
 * 2026-10-26 (pass 39): 49 -> 25 (kscore). Values retail keeps in one
 *   register are one variable: q (a0) holds the radius pointer and the
 *   D_8012C128 / D_80097150 pointers the stores go through; k (v1) holds
 *   the value stored (`k = D_8012C4FC; q = D_8012C128; *q = k;`, `k = -1`,
 *   `k = D_8015E5CC->id;`) and the cell offset `k = (s32)cur - i`, so the
 *   value is loaded before the pointer as in retail. Entry stores reordered
 *   (D_8012C128 = hit first). Left: cell/hit in v0/v1 swapped at entry, the
 *   &D_80101B0C argument pseudo in v0 (retail v1), the quotient's register,
 *   and dz in f2 (retail f12, apparently sharing x).
   2026-10-27 (pass 42): kscore 25 -> 23 (masked 8 -> 6). The cell-id
   store comes before the first header word read (`k = D_8015E5CC->id;
   *D_8012C21C = k; i = *p;`): retail stores before the load, and sched
   cannot move a load across a possibly aliasing store, so the source
   had the store first. Semtest (pass-42 h_da6c.c, content hashing,
   arena at 0xA0000000, 3,000 seeds): identical to the pass-39 draft.
   Cross-type note: retail keeps the area chain (*D_8012C21C ->
   &D_80103AFC[...] -> grid -> cells) in s1, the register of the cell
   count i, although the chain lives in one call-free region. A separate
   pointer variable is allocated a caller-saved register (tried: 58 raw,
   chain in v0), and local or global alloc only put a call-free value in
   s1 when it is the same pseudo as a call-crossing variable. So retail
   used one integer variable for the count and the addresses; promoting
   this needs that evidence accepted (as for 8001364C's stride = 7).
   Left: cell/hit params v0/v1 swapped at entry (cell is local-allocated
   first and takes v0; retail must have had cell global or hit first),
   [-1]/&D_80101B0C v0/v1 roles before both calls (sched1 order decides
   local-alloc priority; 18 expression shapes no better), and the loop
   dx/dz float registers (48 spellings no better).
 * 2026-10-27 (pass 43): same-type form, kscore 23 / masked 6 unchanged.
 *   The chain, count and pointer variables are plain s32 addresses: the
 *   globals that hold addresses (D_8012C21C, D_8012C128, D_80097150,
 *   D_800963BC) and the Cell radius / Area grid fields are declared as s32
 *   addresses (as other files already declare D_80103AFC as u32), so i, q
 *   and k only ever hold s32 values and dereference through casts at use,
 *   like the u32-word walk in func_80045344. Semtest (pass-42 h_da6c.c,
 *   3,000 seeds): identical to the pass-42 draft; mutants caught. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    s32 radius; /* address of the radius float */
    u8 unk8[0x14 - 0x8];
    float x;
    float y;
    float z;
    u8 unk20[0x24 - 0x20];
} Cell;

typedef struct {
    u8 unk0[0x28];
    s32 count0;
    s32 count1;
    s32 count2;
    u8 unk34[0x40 - 0x34];
    s32 total;
    Cell cells[1];
} Grid;

typedef struct {
    s32 unk0;
    s32 id;
    u8 unk8[0xC - 0x8];
    s32 grid; /* address of the Grid */
} Area;

extern Area *D_8015E5CC;
extern Area *D_80103AFC;
extern s32 D_8012C21C; /* address of the area index */
extern s32 D_80096990;
extern s32 D_80097150; /* address of the cell word */
extern s32 D_8012C128; /* address of the hit word */
extern s32 D_800963BC; /* address of the hit word */
extern s32 D_8015E5D4;
extern s32 D_80096984;
extern s32 D_8012C4FC;
extern float D_8010337C;
extern float D_80097158;
extern s32 D_80101B0C;
extern float func_8003EDAC(float, float, Cell *, s32, s32 *);
extern s32 func_8004904C(Area *, s32, s32);

/* Ground height at (x, z): try the cached cell first, then every cell of the
   area containing the point. Returns 1.1754942e-38f (FLT_MIN) on a miss. */
float func_8003DA6C(float x, float z, s32 area, s32 key, s32 cell, s32 hit)
{
    Area *saved = D_8015E5CC;
    float r;
    s32 i;
    float az;
    Cell *cur;
    s32 n;
    s32 *p;
    s32 k;
    s32 q;
    float dz;
    float dx;
    float ax;

    ax = x;
    az = z;
    D_8012C21C = area;
    D_80096990 = key;
    D_8012C128 = hit;
    cur = *(Cell **)cell;
    D_80097150 = cell;
    if ((s32)cur < 0) {
        x -= cur->x;
        x *= x;
        z -= cur->z;
        z *= z;
        q = cur->radius;
        r = *(float *)q;
        r *= r;
        D_800963BC = hit;
        k = *(s32 *)D_800963BC;
        x += z;
        if (!(r < x)) {
            if (k >= 0) {
                D_8015E5D4 = 1;
            } else {
                D_8015E5D4 = 0;
            }
            i = D_8012C21C;
            i = *(s32 *)i;
            i = (s32)&D_80103AFC[i];
            i = ((Area *)i)->grid;
            i = (s32)((Grid *)i)->cells;
            k = (s32)cur - i;
            D_80096984 = ((s32 *)i)[-1] - (u32)k / sizeof(Cell) - 1;
            r = func_8003EDAC(ax, az, cur, D_80096990, &D_80101B0C);
            k = D_8012C4FC;
            *(s32 *)D_8012C128 = k;
            if (r != 1.1754942e-38f) {
                goto cached;
            }
        }
    }
    D_8015E5D4 = 0;
    D_8010337C = ax;
    D_80097158 = az;
    func_8004904C(&D_80103AFC[*(s32 *)D_8012C21C], ax, az);
    p = (s32 *)D_8015E5CC->grid;
    p += 10;
    k = D_8015E5CC->id;
    *(s32 *)D_8012C21C = k;
    i = *p;
    p++;
    i += *p;
    p++;
    i += *p;
    p += 4;
    n = *p;
    p++;
    i--;
    q = ((Cell *)p)->radius;
    ax = D_8010337C;
    az = D_80097158;
next:
    r = *(float *)q;
    dz = az - ((Cell *)p)->z;
    dx = ax - ((Cell *)p)->x;
    dx *= dx;
    dz *= dz;
    n--;
    dx += dz;
    z = az;
    x = ax;
    if (!(r * r < dx)) {
        r = func_8003EDAC(x, z, (Cell *)p, D_80096990, &D_80101B0C);
        k = D_8012C4FC;
            q = D_8012C128;
            *(s32 *)q = k;
        if (r != 1.1754942e-38f) {
        goto found;
        }
    }
    i--;
    p += 9;
    if (i >= 0) {
        q = ((Cell *)p)->radius;
        goto next;
    }
    k = -1;
    q = D_8012C128;
    *(s32 *)q = k;
    D_80096984 = 0;
    D_8015E5CC = saved;
    return 1.1754942e-38f;
found:
    q = D_80097150;
    *(s32 *)q = (s32)p;
    i = D_8012C21C;
    n <<= 8;
    goto done;
cached:
    n = D_80096984;
    i = D_8012C21C;
    n <<= 8;
done:
    n |= *(s32 *)i;
    D_8015E5CC = saved;
    D_80096984 = n;
    return r;
}
