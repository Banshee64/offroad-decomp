/* kmc-flags: -g */
#include "offroad_types.h"

typedef void (*Task)(void);

typedef struct Player Player;
struct Player {
    s32 flags;
    u8 unk4[12 - 4];
    s32 slot;
    u8 unk10[24 - 16];
    void (*unk18)(Player *);
    void (*unk1C)(Player *);
    u8 unk20[4];
    s32 unk24;
    u8 unk28[756 - 40];
}; /* 756 bytes */

typedef struct {
    s32 flags;
    u32 unk4;
    u8 unk8[36 - 8];
} Entry8008277C; /* 36 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern Player D_80103BF0[];
extern Entry8008277C *D_8008277C;
extern s32 D_80096350[];
extern s32 D_800D5310[];
extern s32 D_80082750, D_8008274C;
extern s32 D_80095998, D_8015E5D0;
extern u32 D_800963B8, D_80102238, D_80102068, D_80102210;
extern u32 D_800D5410, D_8012C204, D_8012C33C;
extern s32 D_800963C0, D_8009632C, D_800971C8, D_80101B1C;
extern s32 D_80094970, D_8006DA10, D_80105D84;
extern u32 D_8007F954;
extern s32 D_80101B28, D_800903F4, D_800D541C;
extern void func_80002DA4(Player *);
extern void func_80018CA0(s32);
extern void func_80048330(void);
extern void func_80048410(s32);
extern void func_8004C658(s32);
extern u32 *func_80043E28(Task, u32);
extern u32 *func_80043CF0(Task, u32);
extern void func_800481CC(void), func_80035FD0(void);
extern void func_80043EBC(u32 callback, s32 delay);

/* Link-play host task: runs func_80018CA0 for each local player, then, while
   a link session is active (D_80105D84), scans the player slots: drops
   players whose link bit vanished from D_800D5410 (ending the session when
   fewer than two remain), adopts the highest active slot's settings, and
   counts slots flagged 0x100/0x800/0x200 into the all-ready flags
   D_80101B28, D_800D541C and D_800903F4. When D_800D541C is set it starts
   task func_80035FD0. */
void func_80019024(void)
{
    s32 ready = 0;
    s32 fast = 0;
    s32 done = 0;
    s32 best;
    s32 i;
    s32 j;
    s32 flags;
    s32 slot;
    s32 bit;
    s32 v;
    Player *p;
    Entry8008277C *e;
    u32 *t;

    if (D_800963B8 != 0 && D_80094970 != 0) {
        D_80094970 = 0;
    }
    for (i = 0; i < D_8006DA10; i++) {
        func_80018CA0(i);
    }
    if (D_80082750 == 0) {
        best = D_8008274C;
        D_80102068 = D_800963B8;
        func_80048330();
        D_8012C33C &= ~0x400;
    }
    if (D_80105D84 != 0) {
        if (D_80082750 != 0) {
            func_80048410(135);
            D_80105D84 = 0;
            D_8009632C = 1;
            D_800971C8 = D_80101B1C;
            for (i = 0; i < D_80101B1C; i++) {
                p = &D_80103BF0[i];
                if ((p->flags & 3) == 1) {
                    func_80048410(134);
                    p->flags &= 0x3FFFFFFE; p->unk18 = p->unk1C = func_80002DA4;
                    if (D_80096350[p->slot] != 0) {
                        func_8004C658(D_80096350[p->slot]);
                        D_80096350[p->slot] = 0;
                    }
                }
                p->flags &= ~4;
            }
            D_80101B28 = D_80095998;
            D_800903F4 = D_8015E5D0;
        } else {
            for (i = 0; i < D_80101B1C; i++) {
                p = &D_80103BF0[i];
                flags = p->flags;
                if (!(flags & 1)) {
                    continue;
                }
                slot = p->slot;
                bit = 1 << slot;
                if (!(D_800D5410 & bit)) {
                    if (D_8012C204 & bit) {
                        D_8012C204 &= ~bit;
                        D_800963C0--;
                        func_80048410(134);
                        p->flags &= 0x3FFFFFFE; p->unk18 = p->unk1C = func_80002DA4;
                        if (D_80096350[p->slot] != 0) {
                            func_8004C658(D_80096350[p->slot]);
                            D_80096350[p->slot] = 0;
                        }
                        if (!(D_800D5410 & ~bit)) {
                            D_80082750 |= 2;
                        }
                        D_800971C8 = --D_8009632C;
                        if (D_8009632C < 2) {
                            func_80048410(135);
                            D_80105D84 = 0;
                            D_8009632C = 1;
                            D_800971C8 = D_80101B1C;
                            D_80101B28 = D_80095998;
                            D_800903F4 = D_8015E5D0;
                            for (j = 0; j < D_80101B1C; j++) {
                                p = &D_80103BF0[j];
                                p->flags &= ~4;
                            }
                        }
                    }
                } else if (flags < 0) {
                    e = (Entry8008277C *)(slot * sizeof(Entry8008277C) + (u32)D_8008277C);
                    if ((e->flags & 0xF) == 3 && (D_8012C204 & bit)) {
                        if (best < slot) {
                            best = slot;
                            D_80102238 = e->unk4 & D_8007F954;
                            D_800963B8 = e->unk4 >> 16;
                            D_80102210 = (e->flags & 0xF0) >> 4;
                        }
                        if (!(p->flags & 2) && (D_8008277C[p->slot].flags & 0x400)) {
                            func_80043CF0(func_800481CC, 0x2800);
                        }
                        v = D_8008277C[p->slot].flags;
                        ready += (v & 0x100) > 0;
                        fast += (v & 0x800) > 0;
                        done += (v & 0x200) > 0;
                    }
                    if (p->flags & 0x40000000) {
                        if (p->unk18 != 0) {
                            p->unk18(p);
                        }
                    }
                    if (p->flags & 0x200) {
                        p->unk24 = 0;
                    }
                }
            }
            D_80101B28 = ready == D_800963C0;
            D_800D541C = fast == D_800963C0;
            D_800903F4 = done == D_800963C0;
            goto end;
        }
    }
    for (i = 0; i < D_8006DA10; i++) {
        p = &D_80103BF0[D_800D5310[i]];
        if (p->flags & 0x40000000) {
            if (p->unk18 != 0) {
                p->unk18(p);
            }
        }
        if (p->flags & 0x200) {
            p->unk24 = 0;
        }
    }
end:
    if (D_800D541C != 0) {
        t = func_80043E28(func_80035FD0, 0x801);
        if (t != 0) {
            t[5] = 180;
            D_800D541C = 0;
            D_80094970 = 0;
        }
    }
    func_80043EBC(D_80106000[1], 1);
}
