/* Parked non-matching draft (2026-10-17): asm_diff 45 (from 355). Retail's
 * variable reuse: `off` also holds the s*speed product, `old` holds the
 * initial cell and is updated in place for the tag; the off test shares the
 * flag's source line (with -g, a .line switch between them moves the
 * assembler's hazard nop past the join label). Left: in counts[old]++ the
 * address and the value come out v1/v0 where retail has v0/v1. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x18];
    s32 distance;
    s32 cell;
    s32 unk20;
    s32 unk24;
    s32 vx;
    s32 speed;
    s32 vz;
} Mover;

extern s32 D_800969AC;
extern s32 D_80096984;
extern s32 *D_80082784;
extern s32 D_80100110;
extern float func_8004239C(s32, float *);
extern void func_80043FBC(s32, s32);
extern s32 func_800323F4(s32);
extern u32 *func_80004248(u32 *);
extern void func_8002AADC(u32 *);
extern float func_8003DE0C(float, float, s32 *, s32 *, s32 *, s32 *);
extern s32 func_8003E38C(s32, s32, s32, s32);

/* Thread moving `obj` straight along its heading (word 16) at `m->speed`
   per tick: waits until func_800323F4 accepts obj word 8 minus the start
   distance, then each frame moves it, keeps its cell counts in D_80082784
   and its ground slot (word 2, previous in word 4) up to date, and hands
   it to func_8002AADC after 11520 units. */
void func_80028F34(u32 *obj, Mover *m)
{
    float c;
    float s;
    float dt;
    float y;
    float off;
    s32 *counts;
    u32 hi;
    u32 *link;
    s32 slot;
    s32 old;

    s = func_8004239C(obj[16], &c);
    off = s * (float)m->speed;
    m->vx = off;
    c = c * (float)m->speed;
    counts = D_80082784;
    m->unk20 = 0;
    m->unk24 = -1;
    m->vz = c;
    hi = ((u16 *)obj)[12];
    old = hi & 0xFF;
    m->cell = old;
    hi &= 0xFF00;
wait:
    func_80043FBC(0, 1);
    if (!func_800323F4(obj[8] - m->distance)) {
        goto wait;
    }
    m->distance = 0;
    link = func_80004248(obj);
    if (link != 0) {
        link[2] &= 0x7FFFFFFF;
    }
move:
    func_80043FBC(0, 1);
    if ((float)m->distance >= 11520.0f) {
        func_8002AADC(obj);
        return;
    }
    dt = (float)D_800969AC;
    m->distance = (float)m->distance + dt * (float)m->speed;
    ((float *)obj)[12] += dt * (float)m->vx;
    ((float *)obj)[14] += dt * (float)m->vz;
    counts[m->cell]--;
    y = func_8003DE0C(((float *)obj)[12], ((float *)obj)[14], &m->cell, &D_80100110, &m->unk20, &m->unk24);
    off = (y == 1.17549421e-38f) ? 1.0f : 0.0f; if (off == 0.0f) {
        slot = func_8003E38C(m->unk20, D_80096984, m->cell, obj[2]);
        if ((s32)obj[2] < 0) {
            if (obj[2] != slot) {
                obj[4] = obj[2];
            }
        }
        obj[2] = slot;
    }
    old = m->cell;
    counts[old]++;
    old |= hi;
    old <<= 16;
    old |= 0x8000;
    obj[6] = old;
    goto move;
}
