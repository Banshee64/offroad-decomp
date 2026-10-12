/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 w[11];
} Record44; /* 44 bytes */

typedef struct {
    s32 x;
    float y;
    s32 z;
} Position;

typedef struct {
    u32 unk0;
    s32 unk4;
    s32 unk8;
    u8 unkC[0x3C - 0xC];
    Position pos;
    u8 unk48[72 - 0x48];
} Record80094A70; /* 72 bytes */

extern Record80094A70 D_80094A70[];
extern s32 D_8010227C[];
extern s32 D_800D52D8[];
extern Record80094A70 *D_80100100;
extern Record44 *D_8006C5B8[];
extern Record44 D_8015E698[];
extern Record44 D_80102288[];
extern Record44 D_80094A08[];
extern Record44 D_8006C398;
extern s32 D_801001A0[];
extern s32 D_800963A0[];
extern s32 D_801001DC[];
extern s32 D_800969B8[];
extern s32 D_80095F88[];
extern s32 D_80096330[];
extern s32 D_80105F18[];
extern s32 D_80100198[];
extern s32 D_801067C4[];
extern s32 D_801033F0[];
extern s32 D_80094968;
extern Position D_80105F00[];

/* Reset both players' state records and per-player tables. */
void func_80006C50(void)
{
    s32 i;
    Record80094A70 *obj;

    for (i = 0; i < 2; i++) {
        obj = &D_80094A70[i];
        obj->pos.x = 0;
        obj->pos.z = 0;
        obj->pos.y = 1280.0f;
        obj->unk4 = 0;
        obj->unk0 = 0xFD27D27C;
        obj->unk8 = 0;
        D_8010227C[i] = 1;
        D_800D52D8[i] = 1;
        D_80100100 = obj;
        D_8015E698[i] = *D_8006C5B8[D_8010227C[i]];
        D_80102288[i] = D_8006C398;
        D_80094A08[i] = D_8006C398;
        D_801001A0[i] = 0;
        D_800963A0[i] = 0;
        D_801001DC[i] = 0;
        D_800969B8[i] = -1;
        D_80095F88[i] = 0;
        D_80096330[i] = 0;
        D_80105F18[i] = 0;
        D_80100198[i] = 0;
        D_801067C4[i] = 0;
        D_801033F0[i] = 0;
        D_80094968 = 0;
        D_80105F00[i] = D_80100100->pos;
    }
}
