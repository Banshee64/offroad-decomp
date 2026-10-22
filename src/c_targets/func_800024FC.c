/* 2026-10-22 (pass 29): exact (1,008 bytes, no padding marker). Keys:
 * - bits is not volatile (retail puts the stores in branch delay slots);
 *   the D_8006BFC6 case stores in both arms, so the mode test reloads it.
 * - ref and the later racer pointers are one variable (o, retail t0).
 * - The progress-gap limit reuses `place` (dead there), so it shares a3.
 * - The 0x3F place resets compute `(x << 24) | 0x3F` into d first (fold
 *   would otherwise reassociate the constant onto the masked bits).
 * - Separate locals for the pre-store place read, the |0x80000000 value
 *   and its counter-cleared copy; `++place << 24` for the last-place write.
 * - The ahead-range test is a nested if on o = D_80105FAC[r->place]. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x34 - 0x4];
    s32 lap;
    u8 unk38[0x48 - 0x38];
    u32 bits;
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
    Racer *o;
    u32 b;
    u32 old;
    u32 e;
    s32 place;
    s32 n;
    s32 cur;
    u32 gained;
    s32 cleared;
    s32 d;
    s32 k;
    s32 c;

    o = &D_80103BF0[D_800D5310];
    old = r->bits;
    place = (old >> 24) & 0xF;
    if (D_8006BFC6 != 0) {
        if (place >= r->place) {
            r->bits = old | 0x20000000;
        } else {
            r->bits = old | 0x10000000;
        }
        if (D_80102210.mode == 1) {
            r->bits |= 0x10000000;
        }
        return;
    }
    if (D_8006DA10 == 2 && D_80103BF0[D_800D5314].place > o->place) {
        o = &D_80103BF0[D_800D5314];
    }
    if (D_80102210.mode == 3 && D_80105D84 == 0) {
        n = o->place;
        if (n >= D_80101B1C - 1 && (n - 1 == r->place || n - 2 == r->place)) {
            b = r->bits & ~0x40000000;
            r->bits = b;
            place = 0x2580;
            if (n - 1 == r->place) {
                place = 0x12C0;
            }
            k = r->progress - o->progress;
            if ((place < k) & (k > 0)) {
                r->bits = b | 0x40000000;
                return;
            }
        }
    }
    place = (r->bits >> 24) & 0xF;
    cur = r->place;
    b = r->bits & 0x7FFFFFFF;
    r->bits = b;
    if (cur != place) {
        if (place >= r->place) {
            e = b & 0xFF0000;
            d = (r->place << 24) | 0x3F;
            r->bits = d | e;
        } else {
            gained = b | 0x80000000;
            c = (s32)(gained & 0xFF00) >> 8;
            cleared = gained & 0xFFFF00FF;
            r->bits = cleared;
            if (c != 0) {
                c--;
                if (c == 0) {
                    o = D_80105FA4[r->place];
                    if (!(o->flags & 1)) {
                        r->bits = (cleared & 0xF0FFFFFF) | (++place << 24);
                    }
                }
                r->bits = r->bits | (c << 8);
            } else {
                r->bits = cleared | 0xFF00;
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
        o = D_80105FAC[place];
        k = r->progress - o->progress;
        if ((r->lap >= D_801021C4 - 2) & (k < 0xC80)) {
            r->bits = b | 0x10000000;
        } else {
            r->bits = b & ~0x10000000;
        }
    }
    if (r->place < D_80101B1C - 1) {
        o = D_80105FAC[r->place];
        k = r->progress - o->progress;
        if (k >= 0x3201 && k <= 0x4E1FF && r->lap < D_801021C4 - 2) {
            r->bits |= 0x20000000;
        } else {
            r->bits &= ~0x20000000;
        }
    } else {
        r->bits &= ~0x20000000;
    }
    e = r->bits;
    if (!(e & 0x30000000)) {
        c = e & 0xFF;
        if (c != 0) {
            c--;
            r->bits = (e & ~0xFF) | c;
        } else if (r->place != 0) {
            e = e & 0xFF0000;
            d = ((r->place - 1) << 24) | 0x3F;
            r->bits = d | e;
        }
    }
}
