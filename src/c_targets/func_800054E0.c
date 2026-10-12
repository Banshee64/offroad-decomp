/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 value;
    s32 unk4;
    s32 unk8;
    float unkC;
    float unk10;
    float unk14[6];
} Record80102288; /* 44 bytes */

typedef struct {
    s32 unk0;
    s32 angle;
    u8 unk8[0x3C - 0x8];
    float x;
    float unk40;
    float z;
} Camera;

typedef struct {
    u8 unk0[0x30];
    float x;
    float unk34;
    float z;
    u8 unk3C[0x40 - 0x3C];
    s32 unk40;
} Object;

typedef struct {
    u8 unk0[0x54];
    s32 progress;
    u8 unk58[0x2F4 - 0x58];
} Record80103BF0; /* 0x2F4 bytes */

/* Part of a 0x2F4-byte per-player record (view starts at 0x80096AD4). */
typedef struct {
    u8 unk0[0x20];
    s32 progress;
    u8 unk24[0x2F4 - 0x24];
} Record80096AD4;

extern s32 D_801001F4;
extern s32 D_8010227C[];
extern Object *D_80105F18[];
extern Camera *D_80100100;
extern s32 D_800D5310[];
extern Record80103BF0 D_80103BF0[];
extern Record80096AD4 D_80096AD4[];
extern s32 D_801067C4[];
extern Record80102288 D_80094A08[];
extern Record80102288 D_80102288[];
extern float D_8006C2A4[];
extern Record80102288 *D_8006C5B8[];
extern s32 func_80042868(float, float);
extern void func_80004FB8(Record80102288 *);
extern void func_80006228(Record80102288 *);
extern void func_80004644(Record80102288 *);
extern void func_80005D58(void);

/* Camera modes 10 and 11 for the current player: mode 10 aims at the
   player's object and switches to mode 11 once the leader is more than
   1280 ahead, seeding the D_80094A08 target; mode 11 eases towards the
   mode's preset. Then func_80005D58. */
void func_800054E0(void)
{
    s32 d;

    switch (D_8010227C[D_801001F4]) {
    case 10:
        D_80100100->angle = func_80042868(D_80105F18[D_801001F4]->x - D_80100100->x,
                                          D_80105F18[D_801001F4]->z - D_80100100->z);
        d = D_80103BF0[D_800D5310[0]].progress - D_80096AD4[D_801001F4].progress;
        if (d <= 1280) {
            break;
        }
        D_801067C4[D_801001F4] = 1;
        D_8010227C[D_801001F4] = 11;
        D_80094A08[D_801001F4].value = D_80100100->unk0;
        D_80094A08[D_801001F4].unk4 = D_80105F18[D_801001F4]->unk40 - D_80100100->angle;
        D_80094A08[D_801001F4].unk8 = 0;
        D_80094A08[D_801001F4].unk10 = 0.0f;
        D_80094A08[D_801001F4].unkC = d;
        D_80094A08[D_801001F4].unk14[0] = D_8006C2A4[0];
        D_80094A08[D_801001F4].unk14[1] = D_8006C2A4[1];
        D_80094A08[D_801001F4].unk14[2] = D_8006C2A4[2];
        D_80094A08[D_801001F4].unk14[3] = D_8006C2A4[3];
        D_80094A08[D_801001F4].unk14[4] = D_8006C2A4[4];
        D_80094A08[D_801001F4].unk14[5] = D_8006C2A4[5];
    case 11:
        func_80004FB8(D_8006C5B8[D_8010227C[D_801001F4]]);
        func_80006228(&D_80094A08[D_801001F4]);
        func_80004644(&D_80102288[D_801001F4]);
        break;
    }
    func_80005D58();
}
