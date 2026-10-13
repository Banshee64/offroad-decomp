/* kmc-flags: -g */
#include "offroad_types.h"

typedef void (*Task)(void);

typedef struct {
    s32 count;
    Task *tasks;
} TaskList;

typedef struct {
    u32 unk0;
    u8 unk4[0x38 - 4];
    float unk38;
    u8 unk3C[4];
    float unk40;
    u8 unk44[72 - 0x44];
} Racer94A74; /* 72 bytes */

extern u32 *D_80106000; /* current scheduler context */
extern s32 D_80082750, D_80105D84, D_8012C594, D_8006DA10, D_8006D9E0;
extern float D_800875C4[];
extern float D_800903E0, D_80090408;
extern s32 D_8015E5B0, D_800907EC, D_800949AC;
extern s32 D_801067A4;
extern s16 D_801001EC;
extern s32 D_80101B28, D_80095998, D_800903F4, D_8015E5D0, D_800D541C;
extern s32 D_80094970, D_8006D9DC, D_8012C33C;
extern u8 D_8012C5A4;
extern s32 D_80081838, D_80081840, D_8006EC18, D_8006EC1C;
extern s32 D_8006D9E8[];
extern s32 D_80101B1C;
extern u8 D_801EAE00[], D_801D2728[], D_801E44C0[], D_801D0560[];
extern s32 D_80102118[], D_8009697C[];
extern void *D_8006E148[];
extern s32 D_8006E16C[];
extern void *D_800903EC, *D_800971BC;
extern void *D_80105F64[2];
extern s32 D_800907F0[2];
extern s32 D_8006D18C;
extern Racer94A74 D_80094A74[];
extern s32 D_80102320[];
extern s32 D_8007F804, D_8006D068, D_80103AB4, D_80097184, D_801001D0;
extern s32 D_800D5420, D_80106010, D_80097148;
extern s16 D_800907F8;
extern s32 D_80092944, D_80092948, D_8009294C;
extern s32 D_80101F70, D_80101F74, D_80101F78;
extern TaskList D_8008763C[], D_800875F4[];
extern volatile u32 D_8006D008; /* volatile: retail keeps the -1 argument ahead of the store */
extern void func_80048340(void), func_80030FD0(void), func_80048380(void);
extern void func_80048410(s32);
extern void func_80047458(s32);
extern void func_8004DFE8(s32, s32);
extern void func_80037B00(void);
extern void func_80031054(s32 *, s32);
extern s32 func_80046814(s32);
extern void func_800175C0(s32);
extern void func_80037EA0(void);
extern void func_80048430(s32), func_8004F3E0(s32);
extern void *func_80040DE8(void *, s32 *);
extern void func_80045980(void), func_80048768(void), func_800316E8(void);
extern void func_80001BB8(void), func_80002FEC(void), func_800072BC(void);
extern void func_800011E4(s32 *);
extern void func_8003B0AC(void);
extern void func_80048348(void), func_80048328(s32);
extern u32 *func_80043E28(Task, u32);
extern u32 *func_80043CF0(Task, u32);
extern void func_80043EBC(u32 callback, s32 delay);
extern void func_80035178(void), func_80036974(void), func_8003C2A8(void);
extern void func_80045A40(void), func_80036420(void), func_800042E4(void);
extern void func_80048D54(void), func_8003C7E8(void), func_80003674(void);
extern void func_80019024(void), func_80003470(void);

/* Race setup task: resets link/race flags, plays the intro sound cues,
   starts the track's music (func_800175C0, chosen by D_8006D9E0 and the
   track D_8012C594), loads the track resources, seeds each racer's start
   position from D_80102320, and spawns the track's object tasks
   (D_8008763C/D_800875F4 lists) plus the race-loop tasks. */
void func_80034A08(void)
{
    float f;
    s32 music;
    s32 i;

    if (D_80082750 == 0) {
        func_80048340();
    }
    func_80030FD0();
    f = D_800875C4[D_8012C594];
    D_8015E5B0 = 2;
    D_800903E0 = f;
    if (D_80105D84 == 0 && f < D_80090408) {
        D_800903E0 = D_80090408;
    }
    func_80048410(117);
    if (D_80105D84 != 0) {
        D_800907EC -= 5;
        func_80048410(137);
        func_80048410(D_80105D84 + 137);
    } else {
        func_80048410(124);
    }
    if (D_800949AC != 0) {
        if (D_80105D84 != 0) {
            func_80048410(141);
            func_80048410(D_80105D84 + 141);
        } else {
            func_80048410(128);
        }

    } else {
        music = D_80105D84 != 0 ? 132 : 127;
        func_80048410(music);
    }
    D_801067A4 = 1;
    D_801001EC = 1;
    D_80101B28 = 0;
    D_80095998 = 0;
    D_800903F4 = 0;
    D_8015E5D0 = 0;
    D_800D541C = 0;
    D_80094970 = 0;
    D_8006D9DC = 0;
    D_8012C33C = 0;
    func_80048380();
    D_8012C5A4 = 127;
    if (D_8006DA10 == 1) {
        D_80081838 = D_8006EC18;
    } else {
        D_80081838 = 0;
    }
    D_80081840 = D_8006EC1C;
    func_80047458(15);
    func_8004DFE8(36, 0);
    func_80037B00();
    func_80031054(D_8006D9E8, D_80101B1C);
    if (D_8012C594 == 5) {
        switch (D_8006D9E0) {
        case 0:
            func_800175C0(func_80046814(2) + 9);
            break;
        case 1:
            func_800175C0(9);
            break;
        case 2:
            func_800175C0(10);
            break;
        case 3:
            func_800175C0(11);
            break;
        default:
            break;
        }
    } else {
        switch (D_8006D9E0) {
        case 0:
            func_800175C0(func_80046814(11));
            break;
        case 1:
            func_800175C0(func_80046814(2));
            break;
        case 2:
            func_800175C0(func_80046814(1) + 3);
            break;
        case 3:
            func_800175C0(func_80046814(3) + 5);
            break;
        default:
            break;
        }
    }
    func_80037EA0();
    func_80048430(D_8012C594);
    func_8004F3E0(D_8012C594);
    D_800903EC = func_80040DE8(D_801EAE00, D_80102118);
    D_800971BC = D_801E44C0;
    D_80105F64[0] = func_80040DE8(D_801D2728, D_8009697C);
    D_800907F0[0] = (s32)D_801D0560;
    D_80105F64[1] = func_80040DE8(D_8006E148[D_8012C594], &D_8009697C[1]);
    D_800907F0[1] = D_8006E16C[D_8012C594];
    func_80045980();
    D_8006D18C = 0;
    for (i = 0; i < D_8006DA10; i++) {
        D_80094A74[i].unk38 = D_80102320[0];
        D_80094A74[i].unk40 = D_80102320[1];
        if (D_801067A4 != 1) {
            D_80094A74[i].unk0 -= 0x80000000;
        }
    }
    func_80048768();
    func_800316E8();
    func_80001BB8();
    func_800011E4(D_80102320);
    func_80002FEC();
    D_8007F804 = 1;
    D_8006D068 = 832;
    D_80103AB4 = 0;
    D_80097184 = -1;
    D_801001D0 = 0;
    D_800D5420 = 0;
    D_80106010 = 0;
    D_800907F8 = 0;
    D_80097148 = 0;
    D_80092944 = 0;
    D_80092948 = 0;
    D_8009294C = 0;
    D_80101F70 = 0;
    D_80101F74 = 0;
    D_80101F78 = 0;
    func_80043E28(func_80035178, 0x801);
    for (i = 0; i < D_8008763C[D_8012C594].count; i++) {
        func_80043CF0(D_8008763C[D_8012C594].tasks[i], 0x800);
    }
    for (i = 0; i < D_800875F4[D_8012C594].count; i++) {
        func_80043E28(D_800875F4[D_8012C594].tasks[i], 0x800);
    }
    func_80043E28(func_80036974, 0x1800);
    func_80043E28(func_8003C2A8, 0xC01);
    func_8003B0AC();
    func_80043E28(func_80045A40, 0x800);
    if (D_8006DA10 == 1) {
        func_80043E28(func_80036420, 0x801);
    }
    func_80043CF0(func_800042E4, 0x801);
    func_80043CF0(func_80048D54, 0x800);
    func_800072BC();
    if (D_80105D84 != 0 || D_8006DA10 == 2) {
        for (i = 0; i < D_8006DA10; i++) {
            func_80043E28(func_8003C7E8, 0xC01)[5] = i;
        }
    }
    func_80043E28(func_80003674, 0xC00);
    func_80043E28(func_80019024, 0xC01);
    func_80043E28(func_80003470, 0xC00);
    if (D_80082750 == 0) {
        func_80048348();
    }
    if (D_80105D84 != 0) {
        func_80048328(3);
    }
    D_8006D008 |= 1;
    func_80043EBC(D_80106000[1], -1);
}
