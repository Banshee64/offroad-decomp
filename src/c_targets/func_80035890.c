/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x60];
    s32 place;
    u8 unk68[0x2F4 - 0x68];
} Vehicle; /* 0x2F4 bytes */

extern Vehicle D_80103BF0[];
extern s32 *D_80106000;
extern s32 D_8006D008;
extern float D_8006D9A8;
extern s32 D_8006DA10;
extern float D_800875A4[];
extern u8 D_80087918[];
extern u8 D_80087924[];
extern u8 D_80087934[];
extern u8 D_80087940[];
extern float D_800903E0;
extern float D_80090408;
extern s32 D_80090428;
extern s32 D_800904BC;
extern s32 D_80096178;
extern s32 D_80096410;
extern s32 D_800969AC;
extern s32 D_80097128;
extern s32 D_80097148;
extern volatile s32 D_800D530C;
extern s32 D_800D5310[]; /* selected vehicle per human player */
extern s32 D_80100124;
extern s32 D_80100130;
extern s32 D_801001C4;
extern s32 D_8010220C;
extern s32 D_80105D84;
extern s32 D_80106010;
extern float D_801067B4;
extern s32 D_801067D0;
extern s32 D_8015E5B8;
extern u8 D_80035F70[];
extern void func_80046ED0(s32);
extern s32 func_800476BC(s32);
extern void func_8002FDD0(s32, s32, u8 *);
extern void func_8003AF08(s32, s32, s32);
extern void func_80030A94(s32, s32, s32);
extern void func_80047E28(s32, s32, s32, s32);
extern void func_800480C0(s32);
extern void func_80046C68(void);
extern void func_800440E8(s32, s32);
extern void func_80031DE4(s32);
extern void func_80043EBC(void *, s32);

/* Results-screen step: count down, show the finish labels, then reset when done. */
void func_80035890(void)
{
    s32 i;

    D_8006D008 &= ~1;
    if (D_80106000[8] > 0) {
        if (D_80106000[8] < D_80090428) {
            func_80046ED0(D_80106000[8]);
        }
        D_80106000[8] -= D_800969AC;
        if (D_80106000[8] < 0xB4 && D_80106000[9] == 0) {
            D_80106000[9] = func_800476BC(0x456);
        }
        D_801067B4 += 0.1f;
        if (D_801067B4 > 1.0f) {
            D_801067B4 = 1.0f;
        }
        if (D_8006DA10 == 1) {
            if (D_80103BF0[D_800D5310[0]].flags & 8) {
                D_8010220C = 0xF3;
                D_8006D9A8 = 0.75f;
                D_80100130 |= 4;
                if (D_80103BF0[D_800D5310[0]].place >= 9) {
                    D_8010220C = 0xE6;
                }
                func_8002FDD0(D_8010220C, 0x131, D_80087918);
                D_8006D9A8 = 1.0f;
                D_80100130 &= ~4;
                D_80096410 = (float)D_80096410 - 3.25f;
                func_8003AF08(D_8010220C, D_80096410, D_80103BF0[D_800D5310[0]].place + 1);
                if (D_80106000[7] != 0) {
                    D_8006D9A8 = 0.75f;
                    D_8010220C = 0x100;
                    D_80100130 |= 4;
                    func_80030A94(0x100, 0x14F, D_80106000[7]);
                    D_80100130 &= ~4;
                }
            } else if (D_80105D84 == 0 || D_80106010 == 0) {
                D_8010220C = 0x100;
                D_8006D9A8 = 0.75f;
                D_80100130 |= 4;
                func_8002FDD0(0x100, 0x131, D_80087924);
                D_80100130 &= ~4;
            } else {
                D_8010220C = 0xF3;
                D_8006D9A8 = 0.75f;
                D_80100130 |= 4;
                if (D_80103BF0[D_800D5310[0]].place >= 9) {
                    D_8010220C = 0xE6;
                }
                func_8002FDD0(D_8010220C, 0x131, D_80087934);
                D_8006D9A8 = 1.0f;
                D_80100130 &= ~4;
                D_80096410 = (float)D_80096410 - 3.25f;
                func_8003AF08(D_8010220C, D_80096410, D_80103BF0[D_800D5310[0]].place + 1);
                if (D_80106000[7] != 0) {
                    D_8006D9A8 = 0.75f;
                    D_8010220C = 0x100;
                    D_80100130 |= 4;
                    func_80030A94(0x100, 0x14F, D_80106000[7]);
                    D_80100130 &= ~4;
                }
            }
            if (D_80105D84 != 0 && D_801067D0 == 0) {
                D_8010220C = 0xF3;
                D_8006D9A8 = 0.75f;
                D_80100130 |= 4;
                D_80096410 += 0x1A;
                if (D_80097148 >= 9) {
                    D_8010220C = 0xE6;
                }
                func_8002FDD0(D_8010220C, D_80096410, D_80087940);
                D_80100130 &= ~4;
                D_8006D9A8 = 1.0f;
                D_80096410 = (float)D_80096410 - 3.25f;
                func_8003AF08(D_8010220C, D_80096410, D_80097148 + 1);
                D_80096410 = (float)D_80096410 + 3.25f;
            }
        }
        func_80043EBC((void *)D_80106000[1], 1);
    } else {
        for (i = 0; i < D_8006DA10; i++) {
            func_80047E28(0, 0, 0, i);
        }
        func_800480C0(2);
        do {
        } while (D_800D530C != 0);
        func_80046ED0(D_8015E5B8);
        D_801067B4 = 0.0f;
        D_800904BC = 0;
        func_80046C68();
        func_800440E8(0x800, 0x800);
        func_800440E8(0xA00, 0xA00);
        D_80097128 = 0;
        D_80105D84 = 0;
        D_80096178 = 0;
        D_80100124 = 8;
        for (i = 0; i < D_8006DA10; i++) {
            func_80031DE4(i);
        }
        if (D_8006DA10 == 1 && (D_80103BF0[D_800D5310[0]].flags & 8) && D_801067D0 == 0) {
            if (D_80090408 < D_800903E0 && D_80097148 < 4) {
                D_80090408 = D_800903E0;
            }
            if (D_801001C4 != 1) {
                D_80090408 += D_800875A4[D_80097148];
            }
            if (D_80090408 > 1.0f) {
                D_80090408 = 1.0f;
            } else if (D_80090408 < 0.0f) {
                D_80090408 = 0.0f;
            }
        }
        func_80043EBC(D_80035F70, 2);
    }
}
