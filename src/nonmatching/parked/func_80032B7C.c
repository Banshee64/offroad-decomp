/* Parked non-matching draft (2026-10-12): asm_diff penalty 905.
 * Remaining: store/load order around D_80100198/D_80105F18 and the else
 * branch argument evaluation; several globals are array-typed here. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x34];
    s32 key;
    u8 unk38[0x70 - 0x38];
    float x;
    float unk74;
    float z;
    u8 unk7C[0x2F4 - 0x7C];
} Record80103BF0; /* 0x2F4 bytes */

typedef void (*Task)(void);

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80096178, D_80100124, D_8009616C, D_80096168;
extern s32 D_80097128;
extern s32 D_800D5310[];
extern s32 D_8012C594;
extern s32 D_80082750;
extern s32 D_80090408, D_8015E5B0;
extern u8 D_80094960;
extern float D_800903E0;
extern float D_800875C4[];
extern u8 D_8012C5A4;
extern s32 D_80081840;
extern u8 D_800876D4[];
extern u8 D_801EAE00[], D_801D2728[], D_801E44C0[], D_801D0560[];
extern s32 D_80102118;
extern s32 D_8009697C[];
extern s32 D_800903EC;
extern s32 D_80105F64[];
extern u8 *D_800971BC;
extern u32 D_800907F0[];
extern u8 *D_8006E148[];
extern s32 D_8006E16C[];
extern s16 D_801001EC;
extern s32 D_80101B28, D_80095998, D_800903F4, D_8015E5D0, D_800D541C, D_80094970;
extern u32 D_8006D9DC;
extern s32 D_801067A4;
extern u8 *D_80100100;
extern s32 D_80102320[];
extern s32 D_8006D18C;
extern s32 D_80101B1C;
extern Record80103BF0 D_80103BF0[];
extern s32 D_8006E124[];
extern s32 D_80102210, D_800D5420;
extern s16 D_800907F8;
extern s32 D_8007F804;
extern s32 D_80100198[];
extern s32 D_80105F18[];
extern s32 D_80096A50[];
extern s32 D_8009577C;
extern s32 D_80096288;
extern void func_80048340(void);
extern void func_80030FD0(void);
extern void func_80048380(void);
extern void func_8004DFE8(s32, s32);
extern void func_80031054(u8 *, s32);
extern s32 func_80046814(s32);
extern void func_800175C0(s32);
extern void func_80038040(void);
extern void func_80048430(s32);
extern void func_8004F3E0(s32);
extern s32 func_80040DE8(u8 *, s32 *);
extern void func_800332DC(void);
extern void func_80048768(void);
extern void func_800316E8(void);
extern void func_80001B10(void);
extern void func_800011E4(s32 *);
extern void func_800487FC(s32, s32);
extern void func_80031290(void);
extern void func_80002FEC(void);
extern void func_80031364(void);
extern u32 *func_80043E28(Task, u32);
extern u32 *func_80043CF0(Task, u32);
extern void func_80033090(void), func_80033E54(void), func_80033BDC(void), func_80048360(void);
extern void func_8003C2A8(void), func_800042E4(void), func_80048D54(void), func_80003674(void);
extern void func_8001968C(void), func_80003470(void);
extern void func_80007088(void);
extern void func_80048348(void);
extern void func_80048328(s32);
extern void func_800078A4(s32);
extern void func_80043EBC(u32 callback, s32 delay);

/* Race start task: picks the course variant (cycling D_80100124 0..5 on a
   fresh start), resets race state, loads the course assets, places the
   camera (from the start grid on the first race, else from the player's
   record), and starts the race tasks before ending itself. */
void func_80032B7C(void)
{
    s32 n;

    if (D_80096178 == 0) {
        if (++D_80100124 >= 6) {
            D_80100124 = 0;
        }
    }
    D_8009616C = 0;
    D_80096168 = 0;
    D_800D5310[0] = D_80097128;
    D_8012C594 = D_80100124;
    if (D_80082750 == 0) {
        func_80048340();
    }
    func_80030FD0();
    D_80090408 = 0;
    D_8015E5B0 = 2;
    D_80094960 &= 0x3F;
    D_800903E0 = D_800875C4[D_8012C594];
    func_80048380();
    D_8012C5A4 = 127;
    D_80081840 = 0;
    func_8004DFE8(36, 0);
    func_80031054(D_800876D4, 8);
    if (D_8012C594 == 5) {
        func_800175C0(func_80046814(2) + 9);
    } else {
        func_800175C0(func_80046814(8));
    }
    func_80038040();
    func_80048430(D_8012C594);
    func_8004F3E0(D_8012C594);
    D_800903EC = func_80040DE8(D_801EAE00, &D_80102118);
    D_800971BC = D_801E44C0;
    D_80105F64[0] = func_80040DE8(D_801D2728, &D_8009697C[0]);
    D_800907F0[0] = (u32)D_801D0560;
    D_80105F64[1] = func_80040DE8(D_8006E148[D_8012C594], &D_8009697C[1]);
    D_800907F0[1] = D_8006E16C[D_8012C594];
    func_800332DC();
    D_801001EC = 1;
    D_80101B28 = 0;
    D_80095998 = 0;
    D_800903F4 = 0;
    D_8015E5D0 = 0;
    D_800D541C = 0;
    D_80094970 = 0;
    D_8006D9DC = 0;
    D_801067A4 = 1;
    if (++D_80096178 == 1) {
        *(float *)(D_80100100 + 0x3C) = D_80102320[0];
        *(float *)(D_80100100 + 0x44) = D_80102320[1];
        func_80048768();
        D_8006D18C = 0;
        D_80101B1C = 8;
        func_800316E8();
        func_80001B10();
        func_800011E4(D_80102320);
    } else {
        *(float *)(D_80100100 + 0x3C) = D_80103BF0[D_80097128].x;
        *(float *)(D_80100100 + 0x44) = D_80103BF0[D_80097128].z;
        n = D_8006E124[D_8012C594];
        func_800487FC(n, D_80103BF0[D_80097128].key);
        func_80031290();
    }
    func_80002FEC();
    func_80031364();
    D_80102210 = 1;
    D_800D5420 = 0;
    D_800907F8 = 0;
    D_8007F804 = 1;
    func_80043E28(func_80033090, 0x8801);
    D_80100198[0] = D_80097128;
    D_80100198[1] = D_80097128 + 1;
    D_80105F18[0] = D_80096A50[D_80097128];
    D_80105F18[1] = D_80096A50[D_80097128 + 1];
    func_80043E28(func_80033E54, 0x8801);
    func_80043E28(func_80033BDC, 0x8801);
    if (D_8009577C >= 0) {
        func_80043CF0(func_80048360, 0x8801);
    }
    func_80043E28(func_8003C2A8, 3073);
    func_80043CF0(func_800042E4, 0x8801);
    func_80043CF0(func_80048D54, 0x8801);
    func_80007088();
    func_80043E28(func_80003674, 0x8C00);
    if (D_80082750 == 0) {
        func_80043E28(func_8001968C, 0x8C00);
    }
    func_80043E28(func_80003470, 0x8C00);
    if (D_80082750 == 0) {
        func_80048348();
        if (D_80082750 == 0) {
            func_80048328(7);
        }
    }
    func_800078A4(D_80096288);
    func_80043EBC(D_80106000[1], -1);
}
