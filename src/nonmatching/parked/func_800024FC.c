/* Parked non-matching draft (2026-10-16): asm_diff 2735 (from 6265).
 * Control flow and block order match: the place-gain test is
 * `place >= r->place`, the near-leader test is written as the set
 * condition, and the progress gap in the place-0 case uses a temp. Left:
 * integer register choice (retail keeps r in a2, ref in t0, place in a3 and
 * the masked bits in t1) and the 0x2580/0x12C0 branch shape (bne with the
 * store in its delay slot). */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x34 - 0x4];
    s32 lap;
    u8 unk38[0x48 - 0x38];
    volatile u32 bits;
    u8 unk4C[0x54 - 0x4C];
    s32 progress;
    u8 unk58[0x64 - 0x58];
    s32 place;
    u8 unk68[0x2F4 - 0x68];
} Racer; /* 0x2F4 bytes */

extern Racer D_80103BF0[];
extern s32 D_800D5310;
extern s32 D_800D5314;
extern s16 D_8006BFC6;
extern s32 D_8006DA10;
typedef struct {
    s32 mode;
} GameMode;
extern GameMode D_80102210;
extern s32 D_80105D84;
extern s32 D_80101B1C;
extern s32 D_801021C4;
extern Racer *D_80105FA4[];
extern Racer *D_80105FAC[];

/* Update the AI racer's position flags in `bits`: bit 31 when it gained a
   place, bits 30/29/28 for near-leader, near-ahead and near-behind tests,
   bits 24-27 its last place, bits 8-15 and 0-7 hold-off counters. */
void func_800024FC(Racer *r)
{
    Racer *ref;
    Racer *o;
    u32 b;
    u32 e;
    s32 place;
    s32 n;
    s32 d;
    s32 k;
    s32 c;

    ref = &D_80103BF0[D_800D5310];
    b = r->bits;
    place = (b >> 24) & 0xF;
    if (D_8006BFC6 != 0) {
        d = 0x10000000;
        if (place >= r->place) {
            d = 0x20000000;
        }
        r->bits = b | d;
        if (D_80102210.mode == 1) {
            r->bits |= 0x10000000;
        }
        return;
    }
    if (D_8006DA10 == 2 && D_80103BF0[D_800D5314].place > ref->place) {
        ref = &D_80103BF0[D_800D5314];
    }
    if (D_80102210.mode == 3 && D_80105D84 == 0) {
        n = ref->place;
        if (n >= D_80101B1C - 1 && (n - 1 == r->place || n - 2 == r->place)) {
            b = r->bits & ~0x40000000;
            d = 0x2580;
            r->bits = b;
            if (n - 1 == r->place) {
                d = 0x12C0;
            }
            k = r->progress - ref->progress;
            if ((d < k) & (k > 0)) {
                r->bits = b | 0x40000000;
                return;
            }
        }
    }
    b = r->bits;
    n = r->place;
    place = (b >> 24) & 0xF;
    b &= 0x7FFFFFFF;
    r->bits = b;
    if (n != place) {
        if (place >= r->place) {
            r->bits = (b & 0xFF0000) | ((r->place << 24) | 0x3F);
        } else {
            e = b | 0x80000000;
            c = (s32)(e & 0xFF00) >> 8;
            e &= 0xFFFF00FF;
            r->bits = e;
            if (c != 0) {
                c--;
                if (c == 0 && !(D_80105FA4[r->place]->flags & 1)) {
                    r->bits = (e & 0xF0FFFFFF) | ((place + 1) << 24);
                }
                r->bits = r->bits | (c << 8);
            } else {
                r->bits = e | 0xFF00;
            }
        }
        return;
    }
    if (place > 0) {
        o = D_80105FA4[place];
        k = o->progress - r->progress;
        if ((k <= 0x4E1FF || (o->flags & 1)) && (k >= 0x3201 || r->lap >= D_801021C4 - 2)) {
            r->bits = b | 0x10000000;
        } else {
            r->bits &= ~0x10000000;
        }
    } else {
        k = r->progress - D_80105FAC[place]->progress;
        if ((r->lap >= D_801021C4 - 2) & (k < 0xC80)) {
            r->bits = b | 0x10000000;
        } else {
            r->bits = b & ~0x10000000;
        }
    }
    if (r->place < D_80101B1C - 1 && (u32)(r->progress - D_80105FAC[r->place]->progress - 0x3201) <= 0x4AFFE
        && r->lap < D_801021C4 - 2) {
        r->bits |= 0x20000000;
    } else {
        r->bits &= ~0x20000000;
    }
    b = r->bits;
    if (!(b & 0x30000000)) {
        c = b & 0xFF;
        if (c != 0) {
            c--;
            r->bits = (b & ~0xFF) | c;
        } else if (r->place != 0) {
            r->bits = (b & 0xFF0000) | (((r->place - 1) << 24) | 0x3F);
        }
    }
}
