/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x18];
} Sprite; /* 24 bytes */

typedef struct {
    s32 x;
    s32 y;
} Point;

typedef struct {
    u32 flags;
    s32 type;
    u8 unk8[0x24 - 0x8];
    float unk24;
    u8 unk28[0x2C - 0x28];
    s32 unk2C;
    u8 unk30[0x64 - 0x30];
    s32 place;
    u8 unk68[0xD8 - 0x68];
    float unkD8;
    u8 unkDC[0x2BC - 0xDC];
    s32 unk2BC;
    s32 unk2C0;
    u8 unk2C4[0x2C8 - 0x2C4];
    s32 unk2C8;
    u8 unk2CC[0x2F4 - 0x2CC];
} Racer; /* 0x2F4 bytes */

extern s32 D_800D5310[];
extern Racer D_80103BF0[];
extern Racer *D_80105FA8[];
extern s32 D_80103370;
extern u32 D_80100130;
extern s32 D_800928E0;
extern s32 D_800CF618;
extern s32 D_800907E4;
extern s32 D_80095F90;
extern float D_8006D9A8;
extern s32 D_801033E0;
extern s32 D_8010220C;
extern s32 D_800971C8;
extern s32 D_80096A98;
extern float D_8006E770[];
extern s32 D_80102210;
extern s32 D_80090434;
extern s32 D_800969AC;
extern s32 D_80101B28;
extern s32 D_800970E8;
extern s32 D_8006E6A0[];
extern s32 D_8006E680[];
extern s32 D_8006E6C0[];
extern s32 D_8006E6E0[];
extern s32 D_8010227C[];
extern float D_8009628C;
extern u8 D_8012C257;
extern s32 D_80105FD0[];
extern s32 D_80105D98[];
extern float D_8009717C[];
extern float D_8015E674[];
extern float D_80095F80[];
extern s32 D_8006E660[];
extern Point D_8006E720[];
extern s32 D_8006E748[];
extern s32 D_80096410;
extern Sprite D_801ACC40[];
extern Sprite D_801ACD90[];
extern Sprite D_801BE970[];
extern Sprite D_801BE7D8[];
extern Sprite D_801BE8C8[];
extern Sprite D_801BE778[];
extern Sprite D_801BE790[];
extern s32 D_8012C598[3];
extern s32 D_8006E650;
extern s32 D_8012C244;
extern Racer *D_800D5420;
extern s32 D_8006D9D8;
extern s32 D_8006DA10;
extern s32 D_800904BC;
extern s32 D_801067B4;
extern void func_8002FB10(s32);
extern void func_80030544(s32, s32, s32);
extern void func_8003048C(s32, s32, s32);
extern void func_8003AB20(Sprite *, s32, s32, s32, s32);
extern void func_8003A450(s32, s32, s32, s32, s32, s32);
extern void func_80047E28(s32, s32, s32, s32);
extern void func_800475FC(s32, s32, float, s32);
extern void func_80039C54(s32);
extern void func_8003A1A8(s32, float, s32);
extern void func_8003CDDC(void);
extern void func_8003AE88(s32, s32);
extern void func_8003AC7C(s32, s32);
extern void func_8003CABC(void);

/* Per-player race HUD (player p, rows 15 px apart): lap counter, position,
   the speed gauge and, in race mode 3, the engine sound pitch (smoothed with
   D_8009628C) plus boost/skid sound triggers; then the item icon and the
   finish banner. One int (b) is reused for the blink test, the position
   count and the engine pitch, and one float (f) likewise; that is what gives
   retail's registers. */
void func_80039160(s32 p)
{
    Racer *r = &D_80103BF0[D_800D5310[p]];
    s32 i;
    s32 y;
    s32 a;
    s32 b;
    float t;
    float f;

    func_8002FB10(0);
    D_80103370 = 0;
    func_8002FB10(1);
    D_80100130 |= 4;
    func_80030544(0x1CC, 0x9C - p * 15, r->unk2C8);
    func_8002FB10(0);
    if (r->unk2C0 != 0) {
        f = r->unk2C0 * 0.06666667f;
        b = f;
        if (r->unk2C0 > 240 || !(b & 1)) {
            func_8003AB20(D_801BE970, 13, 0xAB, D_800928E0, D_800CF618);
        }
    }
    b = 0;
    for (i = r->place - 1; i >= 0; i--) {
        if (!(D_80105FA8[i]->flags & 4)) {
            b++;
        }
    }
    D_8006D9A8 = 1.0f;
    func_8003A450(b + 1, 0x25, 0x8E - p * 15, D_800907E4, D_80095F90, 0);
    D_801033E0 = 0;
    func_8003048C(D_8010220C - 6, 0x98 - p * 15, 0x2F);
    func_80030544(D_8010220C + 1, 0x98 - p * 15, D_800971C8);
    D_801033E0 = 0;
    func_8002FB10(0);
    if (D_80096A98 != 0) {
        if ((D_8006E770[p] = r->unkD8 * 0.000125f) > 1.0f) {
            D_8006E770[p] = 1.0f;
        }
        if (D_80102210 == 3 && !(r->flags & 8)) {
            D_80090434 -= D_800969AC;
            if (D_80090434 < 0) {
                if (D_80101B28 != 0) {
                    D_800970E8--;
                    if (D_800970E8 < 16) {
                        D_800970E8 = 16;
                    }
                } else {
                    D_800970E8 += 4;
                    if (D_800970E8 > 40) {
                        D_800970E8 = 40;
                    }
                }
                D_80090434 += 15;
            }
            t = D_8006E770[p];
            f = t * 0.75f + t * 0.25f * t;
            a = (s32)(f * (float)D_8006E6A0[r->type]) + D_8006E680[r->type];
            b = (s32)(t * 32.0f) + D_8006E6C0[r->type];
            f = 0.0f;
            if (D_8010227C[p] == 0) {
                f = 40.0f;
            } else if (D_8010227C[p] == 1) {
                f = 16.0f;
            }
            if (r->unk2BC != 0) {
                a += 0x20;
                f += 24.0f;
            }
            D_8009628C = f * 0.33f + D_8009628C * 0.67f;
            b += (s32)D_8009628C;
            if (r->unk2C > 0) {
                b += D_8006E6E0[r->unk2C];
            } else {
                b += D_8006E6E0[0];
            }
            func_80047E28(a & 0xFF, (D_800970E8 + b) & 0xFF, D_8012C257, p);
            if (D_80105FD0[p] != 0) {
                D_80105FD0[p] -= D_800969AC;
                if (D_80105FD0[p] < 0) {
                    D_80105FD0[p] = 0;
                }
            }
            if (D_80105D98[p] == 1 && (float)r->unk2C < D_8009717C[p] && r->unk2C != 0) {
                if (D_80105FD0[p] == 0) {
                    func_800475FC(0x294, 0xEF, 1.0f, p);
                    D_80105FD0[p] = 60;
                }
                D_800970E8 += 9;
                if (D_800970E8 > 32) {
                    D_800970E8 = 32;
                }
            }
            if (r->unkD8 - D_8015E674[p] > 450.0f && r->unk24 != 0.0f && r->unk2C == 0) {
                if (D_80105FD0[p] == 0) {
                    func_800475FC(D_8006E660[r->type], 0xEF, 1.0f, p);
                    D_80105FD0[p] = 60;
                }
                D_800970E8 += 9;
                if (D_800970E8 > 32) {
                    D_800970E8 = 32;
                }
            }
            D_8015E674[p] = r->unkD8;
            D_80095F80[p] = r->unk24;
            D_8009717C[p] = r->unk2C;
        }
        y = -90 - p * 15;
        func_80039C54(y);
        func_8003AB20(D_801BE7D8, 0x1AA, 0xAF - p * 15, D_800928E0, D_800CF618);
        func_8003AB20(D_801BE7D8 - 2, 0x192, 0xAF - p * 15, D_800928E0, D_800CF618);
        f = D_8006E770[p] * 16.0f;
        i = (s32)((float)(s32)f + 0.01f);
        func_8003A1A8(i, f - (float)i, y);
    }
    if (r->unk2C >= 0) {
        D_8010220C = D_8006E720[r->unk2C].x;
        D_80096410 = D_8006E720[r->unk2C].y - 90 - p * 15;
        func_8003AB20(&D_801ACC40[D_8006E748[r->unk2C]], D_8010220C, D_80096410, D_800907E4, D_80095F90);
    } else {
        func_8003AB20(D_801ACD90, 0x1C8, 0xD6 - p * 15, D_800907E4, D_80095F90);
        func_8003AB20(D_801BE8C8, 0xC2, 0xA5 - p * 15, D_800928E0, D_800CF618);
    }
    if (D_80105D98[p] == 1) {
        func_8003AB20(D_801BE790, 0x1B6, 0x105 - p * 15, D_800928E0, D_800CF618);
    } else {
        func_8003AB20(D_801BE778, 0x1B6, 0x105 - p * 15, D_800928E0, D_800CF618);
    }
    D_8012C598[0] = 0;
    D_8012C598[1] = 0;
    D_8012C598[2] = 0;
    D_801033E0 = 0;
    D_8006E650 = 0;
    D_8012C244 = 0;
    if ((r->flags & 8) && D_800D5420 == r) {
        if (D_8006D9D8 != 0 && D_8006DA10 == 1) {
            func_8003CDDC();
            func_8003AE88(0x84, 0xF5);
        } else {
            func_8003AE88(0x84, 0xA5);
        }
    }
    if (D_800904BC != 0) {
        func_8003AC7C(D_800904BC - 1, D_801067B4);
    }
    func_8003CABC();
}
