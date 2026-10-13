/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct Player Player;
struct Player {
    s32 flags;
    u8 pad4[0xC];
    s32 *unk10;
    void (*unk14)(Player *);
    u8 pad18[0x1C];
    s32 unk34;
    u8 pad38[0x18];
    s32 unk50;
    s32 unk54;
    u8 pad58[0x4];
    float unk5C;
    u8 pad60[0x10];
    Vec3f unk70;
    u8 pad7C[0xF8];
    s32 unk174;
    u8 pad178[0x64];
    s32 unk1DC;
    u8 pad1E0[0xD8];
    float unk2B8;
    u8 pad2BC[0x10];
    float unk2CC;
    float unk2D0;
    u8 pad2D4[0x4];
    float unk2D8;
    float unk2DC;
    u8 pad2E0[0x4];
    float unk2E4;
    Vec3f unk2E8;
}; /* 0x2F4 bytes */

typedef struct {
    s32 flags;
    u8 unk4[12];
} Entry103AFC; /* 16 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern Player D_80103BF0[];
extern Player *D_80105FA8[];
extern Player *D_800970D0;
extern Entry103AFC *D_80103AFC;
extern s32 D_800CF608, D_8006D18C, D_800969AC, D_80105FFC;
extern float D_8006D190[16];
extern float D_8006D188, D_80105EA8;
extern s32 D_801000FC, D_80101B28, D_80101D54, D_80101B1C;
extern float D_80088064, D_800903E0, D_80101B24;
extern s32 D_8008805C, D_80088060;
extern s16 D_8006BFC6;
extern void func_80000470(Player *), func_80000A94(Player *);
extern float func_800004C0(Player *);
extern void func_80007760(Player *, s32);
extern void func_80003CC8(Player *), func_80003DF0(Player *);
extern void func_80043EBC(u32 callback, s32 delay);

/* Per-frame player physics task. Advances the frame-time ring (D_8006D190),
   handles the catch-up mode (D_801000FC: picks the first active player in
   D_80105FA8 as leader and computes each trailing player's boost into
   unk2B8), then for every player saves the previous position, runs the
   physics step with the boost temporarily applied to the tuning fields,
   and fires lap/checkpoint callbacks when unk174/unk1DC change. */
void func_80003674(void)
{
    s32 i;
    Player *p;

    D_800CF608 = 0;
    D_8006D188 = D_8006D190[D_8006D18C] + 750.0f;
    D_8006D18C = (D_8006D18C + 1) & 0xF;
    D_80105FFC = D_800969AC;
    D_80105EA8 = 1.0f;
    if (D_800969AC >= 5) {
        D_80105FFC = 4;
    }
    D_801000FC = D_80101B28;
    if (D_801000FC != 0) {
        if ((D_80101D54 -= D_800969AC) <= 0) {
            while ((D_80101D54 += 2) <= 0) {
            }
        } else {
            D_801000FC = 0;
        }
        D_800970D0 = 0;
        for (i = 0; D_800970D0 == 0 && i < D_80101B1C; i++) {
            if (D_80105FA8[i]->flags & 1) {
                D_800970D0 = D_80105FA8[i];
            }
        }
    }
    for (i = 0; i < D_80101B1C; i++) {
        p = &D_80103BF0[i];
        p->unk2E8 = p->unk70;
    }
    for (i = 0; i < D_80101B1C; i++) {
        p = &D_80103BF0[i];
        if (D_801000FC != 0 && !(p->flags & 8) && D_800970D0 != 0) {
            if ((D_80088064 = D_800970D0->unk54 - p->unk54) < 0.0f) {
                D_80088064 = 0.0f;
            }
            if ((D_80088064 *= 2.6041667e-5f) > 1.0f) {
                D_80088064 = 1.0f;
            }
            if (D_8006BFC6 == 0 && !(p->flags & 1)) {
                D_80088064 *= D_800903E0 * 0.65f + 0.35f;
            }
            if ((D_80088064 -= p->unk2B8) < 0.0f) D_80088064 *= 0.01f; else D_80088064 *= 0.3f;
            p->unk2B8 += D_80088064;
        } else {
            p->unk2B8 = 0.0f;
        }
        D_8008805C = p->unk174;
        D_80088060 = p->unk1DC;
        func_80000470(p);
        D_80088064 = p->unk2B8;
        p->unk2D8 += D_80088064 * 0.1f;
        p->unk2D0 += D_80088064 * 0.3f;
        p->unk2CC += D_80088064 * 0.25f;
        p->unk2DC -= D_80088064 * 0.2f;
        if (D_8006BFC6 == 0) {
            p->unk2E4 += D_80088064 * ((1.0f - D_80101B24) * 7.822222f + 62.577778f);
        }
        if (p->unk14 != 0) {
            p->unk14(p);
        }
        p->unk2D8 -= D_80088064 * 0.1f;
        p->unk2D0 -= D_80088064 * 0.3f;
        p->unk2CC -= D_80088064 * 0.25f;
        p->unk2DC += D_80088064 * 0.2f;
        if (D_8006BFC6 == 0) {
            p->unk2E4 -= D_80088064 * ((1.0f - D_80101B24) * 7.822222f + 62.577778f);
        }
        func_80000A94(p);
        p->unk5C = func_800004C0(p);
        p->unk10[8] = p->unk50;
        if (!(p->flags & 8)) {
            if (D_8008805C != p->unk174) {
                func_80007760(p, p->unk174);
                if (D_8008805C > p->unk174 && (p->flags & 0x100)) {
                    func_80003CC8(p);
                }
            } else if (D_80088060 != p->unk1DC) {
                func_80007760(p, p->unk1DC);
                if (D_80088060 > p->unk1DC && (p->flags & 0x100)) {
                    func_80003CC8(p);
                }
            }
            if (D_80103AFC[p->unk34].flags & 8) {
                func_80003DF0(p);
            }
        }
    }
    func_80043EBC(D_80106000[1], 1);
}
