/* kmc-flags: -g */
/* Ground height at (x, z): try the cached cell first, then every cell of
 * the area containing the point. Returns 1.1754942e-38f (FLT_MIN) on a miss.
 *
 * Matching notes (pass 44, evidence from retail's registers):
 * - The cell-cache parameter is reused as the function's scratch integer
 *   (hit word, cell offset/quotient/index, D_8012C4FC copies, -1): retail
 *   loads it into v1 at entry and keeps all of those values in v1.
 * - `key` is reused for the reloaded D_80096990 argument (retail loads it
 *   straight into a3, early, which needs a multiply-set variable).
 * - `e` carries &D_80101B0C into both calls; being set twice keeps the
 *   la early in the cached block, as in retail.
 * - The radius load is written in both loop predecessors; jump2 merges the
 *   two tails, so the back edge jumps to the shared load (retail's
 *   `lw a0,4(s0); j` back edge) and r stays live through the loop body.
 * - Address-holding globals and fields are s32, as elsewhere for
 *   D_80103AFC. */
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
    s32 *e;
    s32 i;
    float az;
    Cell *cur;
    s32 n;
    s32 *p;
    s32 q;
    float dz;
    float dx;
    float ax;

    ax = x;
    az = z;
    D_8012C21C = area;
    D_80096990 = key;
    D_80097150 = cell;
    cur = *(Cell **)cell;
    D_8012C128 = hit;
    if ((s32)cur < 0) {
        x -= cur->x;
        x *= x;
        z -= cur->z;
        z *= z;
        q = cur->radius;
        r = *(float *)q;
        r *= r;
        D_800963BC = hit;
        cell = *(s32 *)D_800963BC;
        x += z;
        if (!(r < x)) {
            if (cell >= 0) {
                D_8015E5D4 = 1;
            } else {
                D_8015E5D4 = 0;
            }
            i = D_8012C21C;
            i = *(s32 *)i;
            i = (s32)&D_80103AFC[i];
            i = ((Area *)i)->grid;
            i = (s32)((Grid *)i)->cells;
            cell = (s32)cur - i;
            cell = (u32)cell / sizeof(Cell);
            cell = ((s32 *)i)[-1] - cell;
            cell--;
            D_80096984 = cell;
            e = &D_80101B0C;
            key = D_80096990;
            r = func_8003EDAC(ax, az, cur, key, e);
            cell = D_8012C4FC;
            *(s32 *)D_8012C128 = cell;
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
    cell = D_8015E5CC->id;
    *(s32 *)D_8012C21C = cell;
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
    r = *(float *)q;
next:
    dx = ax - ((Cell *)p)->x;
    dx *= dx;
    x = az - ((Cell *)p)->z;
    x *= x;
    r *= r;
    n--;
    dz = x + dx;
    z = az;
    x = ax;
    if (!(r < dz)) {
        e = &D_80101B0C;
        key = D_80096990;
        r = func_8003EDAC(x, z, (Cell *)p, key, e);
        cell = D_8012C4FC;
        q = D_8012C128;
        *(s32 *)q = cell;
        if (r != 1.1754942e-38f) {
            goto found;
        }
    }
    i--;
    p += 9;
    if (i >= 0) {
        q = ((Cell *)p)->radius;
        r = *(float *)q;
        goto next;
    }
    cell = -1;
    q = D_8012C128;
    *(s32 *)q = cell;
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
