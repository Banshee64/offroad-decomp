/* kmc-flags: -g */
#include "offroad_types.h"

typedef void (*Task)(void);

typedef struct {
    s32 a, b, c;
} Time3;

typedef struct {
    u8 unk0[0x4];
    s32 unk4;
    u8 unk8[0x2F4 - 0x8];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80082750, D_80082738;
extern u8 D_8012C170, D_800971CC, D_80102328, D_80094960, D_8012C5A4;
extern s32 D_8015E5B0;
extern s32 D_8006D9E8, D_8006D9EC, D_8006D9F0, D_8006D9F4;
extern u8 D_800876B4[];
extern s32 D_8007F804;
extern u32 D_8006D068;
extern s32 D_80081838, D_80081840;
extern s32 D_80102210;
extern s32 D_800CF620, D_8012C33C, D_800963C0, D_800949AC;
extern s32 D_8010227C[];
extern s32 D_8012C204, D_8009496C;
extern s32 D_8006EC18, D_8006EC1C;
extern s32 D_80097184;
extern s32 D_8006DA10;
extern Time3 D_8009718C, D_80092944;
extern s32 D_80097198;
extern s32 D_800D5310[];
extern Record80103BF0 D_80103BF0[];
extern s32 D_80092940, D_800949F8;
extern float D_80090408;
extern float D_800875C4[];
extern volatile s32 D_800D530C;
extern s32 D_8012C218;
extern s32 D_8006D9B0;
extern s32 D_80096370, D_80100124;
extern void func_8004F3E0(s32);
extern void func_80048340(void);
extern void func_8004DFE8(s32, s32);
extern void func_80030FD0(void);
extern void func_80048380(void);
extern void func_80031054(u8 *, s32);
extern void func_800332DC(void);
extern void func_8030EF04(void);
extern void func_80044300(void);
extern void func_80048348(void);
extern u32 *func_80043E28(Task, u32);
extern u32 *func_80043CF0(Task, u32);
extern void func_800311E0(void);
extern void func_80048160(void);
extern void func_80046D4C(void);
extern void func_80048310(void);
extern void func_80048068(s32);
extern void func_80004420(void), func_8030D4F8(void), func_8030D078(void), func_8031C454(void);
extern void func_8031EF68(void), func_8031FB20(void), func_80048320(void), func_80033E54(void);
extern void func_80033BDC(void), func_803159E4(void), func_8003452C(void);
extern void func_80043EBC(u32 callback, s32 delay);

/* Front-end/game-mode start task: resets display state, then starts the
   tasks for the game state in D_80102210 (0 race, 2 attract, 4 results,
   6 return to menu, 7 time trial) and ends itself. */
void func_80032630(void)
{
    u32 *t;

    func_8004F3E0(9);
    D_8012C170 = 255;
    D_800971CC = 255;
    D_80102328 = 255;
    if (D_80082750 == 0) {
        func_80048340();
    }
    func_8004DFE8(5, 0);
    func_80030FD0();
    D_8015E5B0 = 2;
    D_80094960 &= 0x3F;
    func_80048380();
    D_8012C5A4 = 127;
    D_8006D9E8 = 0;
    D_8006D9EC = 1;
    D_8006D9F0 = 2;
    D_8006D9F4 = 3;
    func_80031054(D_800876B4, 8);
    func_800332DC();
    func_8030EF04();
    func_80044300();
    D_8007F804 = 1;
    D_8006D068 = 832;
    D_80081838 = D_80082738;
    D_80081840 = D_80082738;
    if (D_80082750 == 0) {
        func_80048348();
    }
    switch (D_80102210) {
    case 4:
        D_800CF620 = 0;
        D_8012C33C = 0;
        D_800963C0 = 1;
        D_800949AC = 1;
        D_8010227C[0] = 8;
        D_8012C204 = D_8009496C;
        D_80081838 = D_8006EC18;
        D_80081840 = D_8006EC1C;
        func_80043E28(func_80004420, 0xC000)[5] = 0;
        if (D_80097184 != -1 && D_8006DA10 == 1) {
            D_8009718C = D_80092944;
            D_80097198 = D_80103BF0[D_800D5310[0]].unk4;
            func_80043CF0(func_8030D4F8, 0xC000);
        } else {
            func_800311E0();
            D_80102210 = 2;
            func_80043CF0(func_8030D078, 0xC000);
        }
        break;
    case 6:
        func_80048160();
        D_80092940 = 900;
        D_800949F8 = 0;
        D_80102210 = 0;
        D_80090408 = D_800875C4[0];
        while (D_800D530C != 0) {
        }
        goto race;
    case 2:
        func_80046D4C();
        if (D_80082750 & 2) {
            func_80048310();
        }
        D_800CF620 = 0;
        D_8012C33C = 0;
        D_800963C0 = 1;
        D_8012C204 = D_8009496C;
        func_80048068(0);
        D_8006D068 = 832;
        D_80081838 = D_8006EC18;
        D_80081840 = D_8006EC1C;
        func_800311E0();
        D_8010227C[0] = 8;
        func_80043E28(func_80004420, 0xC000)[5] = 0;
        D_8012C218 = 0;
        t = func_80043CF0(func_8031C454, 0xC000);
        t[5] = (u32)func_8031EF68;
        t[6] = 1;
        while (D_800D530C != 0) {
        }
        break;
    case 0:
        if (D_80082750 & 2) {
            func_80048310();
            if (D_80082750 == 0) {
                func_80043CF0(func_80048320, 17);
                break;
            }
        }
    race:
        D_800CF620 = 6;
        D_8012C33C = 0;
        if (D_8006D9B0 == 1) {
            D_8012C218 = D_8006D9B0;
            t = func_80043CF0(func_8031C454, 0xC000);
            t[5] = (u32)func_8031FB20;
            t[6] = 0;
            break;
        }
        func_80043E28(func_80033E54, 0xC000);
        func_80043E28(func_80033BDC, 0xC000);
        func_80043CF0(func_803159E4, 0xC000);
        break;
    case 7:
        D_800CF620 = 6;
        D_8012C33C = 0;
        if (D_80082750 == 0) {
            func_80043E28(func_8003452C, 0xC000);
        }
        func_80043E28(func_80033E54, 0xC000);
        func_80043E28(func_80033BDC, 0xC000);
        D_8010227C[0] = 8;
        D_80096370 = D_80100124;
        func_80043E28(func_80004420, 0xC000)[5] = 0;
        func_80043CF0(func_8030D4F8, 0xC000);
        break;
    }
    func_80043EBC(D_80106000[1], -1);
}
