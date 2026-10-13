/* kmc-flags: -g */
#include "offroad_types.h"

typedef void (*Task)(void);

typedef struct {
    u32 flags;
    u32 unk4;
    u8 unk8[36 - 8];
} Entry8008277C; /* 36 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80082750, D_8008274C;
extern Entry8008277C *D_8008277C;
extern s32 D_80095998, D_8015E5D0;
extern u32 D_800963B8, D_80102238, D_80102068;
extern u32 D_800D5410, D_8012C204;
extern s32 D_800963C0;
extern u32 D_8007F954;
extern s32 D_80101B28, D_800903F4;
extern u32 D_80092954, D_8010394C;
extern s32 D_800CF620;
extern u32 D_8012C350, D_8006EC14;
extern void func_80048330(void);
extern u32 *func_8004424C(Task);
extern void func_8004407C(u32 *);
extern u32 *func_80043E28(Task, u32);
extern u32 *func_80043CF0(Task, u32);
extern void func_800440E8(s32, s32);
extern void func_80007894(void);
extern void func_80046C68(void);
extern void func_80034920(void), func_80048360(void), func_80048320(void);
extern void func_80043EBC(u32 callback, s32 delay);

/* Link-play slot task: publishes this machine's state in its D_8008277C
   slot, then scans the four slots: drops slots that disappeared (mask in
   D_800D5410) from D_8012C204, adopts the highest active slot's settings,
   counts slots flagged 0x100/0x200 (all-ready flags D_80101B28 and
   D_800903F4) and waiting slots, keeps task func_80034920 running while
   any slot waits, and aborts to the menu when a slot reports state 5. */
void func_8001968C(void)
{
    s32 waiting = 0;
    s32 ready = 0;
    s32 done = 0;
    s32 cur;
    s32 i;
    s32 mask;
    u32 state;
    u32 *t;

    if (D_80082750 != 0) {
        func_80043EBC(D_80106000[1], -1);
        return;
    }
    cur = D_8008274C;
    D_8008277C[cur].flags = 7;
    if (D_80095998 != 0) {
        D_8008277C[cur].flags = 263;
    }
    if (D_8015E5D0 != 0) {
        D_8008277C[cur].flags |= 0x200;
    }
    D_8008277C[cur].unk4 = (D_800963B8 << 16) | D_80102238;
    D_80102068 = D_800963B8;
    func_80048330();
    for (i = 3, mask = 8; i >= 0; i--, mask >>= 1) {
        if (!(D_800D5410 & mask)) {
            if (D_8012C204 & mask) {
                D_8012C204 &= ~mask;
                D_800963C0--;
            }
            continue;
        }
        state = D_8008277C[i].flags & 0xF;
        if (state == 7) {
            if (D_8012C204 & mask) {
                if (cur < i) {
                    cur = i;
                    D_800963B8 = *(u16 *)&D_8008277C[i].unk4;
                    D_80102238 = D_8008277C[i].unk4 & D_8007F954;
                }
                ready += (s32)(D_8008277C[i].flags & 0x100) > 0;
                done += (s32)(D_8008277C[i].flags & 0x200) > 0;
            }
        } else {
            if (D_8012C204 & mask) {
                D_8012C204 &= ~mask;
                D_800963C0--;
            }
            if (state == 5) {
                goto quit;
            }
        }
        waiting += state < 2;
    }
    D_80101B28 = ready == D_800963C0;
    D_800903F4 = done == D_800963C0;
    D_80092954 = D_8010394C;
    t = func_8004424C(func_80034920);
    if (t != 0) {
        if (waiting == 0) {
            func_8004407C(t);
            goto end;
        }
        goto set;
    }
    goto spawn;
quit:
    func_800440E8(2048, 2048);
    func_800440E8(2560, 2560);
    func_80043CF0(func_80048320, 17);
    func_80007894();
    func_80046C68();
    D_800CF620 = 8;
    D_8012C350 = D_8006EC14;
    func_80043EBC(D_80106000[1], -1);
    return;
spawn:
    if (waiting != 0) {
        t = func_8004424C(func_80048360);
        if (t != 0) {
            func_8004407C(t);
        }
        t = func_80043E28(func_80034920, 0x8800);
        if (t != 0) {
            t[5] = 20;
        }
    set:
        t[6] = waiting + D_800963C0;
    }
end:
    func_80043EBC(D_80106000[1], 1);
}
