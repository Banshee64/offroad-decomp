/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

typedef struct {
    s32 yaw;
    s32 pitch;
    s32 roll;
    float height;
    float dist;
    float blend[3];
    float scale[3];
} Record80102288; /* 44 bytes */

typedef struct {
    s32 yaw;
    s32 pitch;
    u8 unk8[0x48 - 0x8];
} Camera; /* 0x48 bytes */

typedef struct {
    u8 unk0[0x14];
    u32 flags;
    u8 unk18[0x3C - 0x18];
    s32 yaw;
    s32 pitch;
} Object;

extern s32 D_8006C238;
extern float D_8006C244;
extern float D_8006C258;
extern s32 D_8006C264;
extern float D_8006C270;
extern float D_8006C284;
extern float D_8006C2C8;
extern Record80102288 *D_8006C5B8[];
extern s32 D_8006DA10;
extern u32 D_8007F974;
extern u8 D_80094960;
extern s32 D_800949AC;
extern Camera D_80094A70[];
extern Object *D_80096A50[];
extern s32 D_80097120;
extern s32 D_80097124;
extern s32 D_800D52D8[];
extern s32 D_800D5310[];
extern Camera *D_80100100;
extern s32 D_80100198[];
extern s32 D_801001F4;
extern s32 D_8010227C[];
extern Record80102288 D_80102288[];
extern Object *D_80105F18[];
extern s32 D_801067C4[];
extern s32 D_8012C594;
extern s32 D_8015E600[];
extern Record80102288 D_8015E698[];
extern void func_80004420(void);
extern void func_80004644(Record80102288 *);
extern void func_800059BC(void);
extern void func_80005D58(void);
extern void func_80006078(Record80102288 *, s32);
extern u32 *func_80043E28(void (*)(void), u32);
extern void func_80048F2C(void);

/* Race camera setup: pick the follow-camera constants for one or two
   players, then for each player bind its camera and car object, choose the
   camera mode (from D_8015E600, or 2 when D_800949AC is clear), load that
   mode's preset and seed the camera from it, and start its task. The
   per-branch stores cross-jump into the shared tail retail has. */
/* Race camera setup: pick the follow-camera constants for one or two
   players, then for each player bind its camera and car object, choose the
   camera mode (from D_8015E600, or 2 when D_800949AC is clear), load that
   mode's preset and seed the camera from it, and start its task. The
   per-branch stores cross-jump into the shared tail retail has. */
void func_800072BC(void)
{
    s32 i;
    Object *obj;

    D_80094960 &= 0xF1;
    if (D_8006DA10 < 2) {
        D_8006C238 = 0xFDDDDDDD;
        D_8006C264 = 0xF8E38E36;
        D_8006C244 = 896.0f;
        D_8006C258 = 0.2f;
        D_8006C270 = 1408.0f;
        D_8006C284 = 0.15f;
        D_8006C2C8 = 896.0f;
    } else {
        D_8006C238 = 0xFE93E93E;
        D_8006C244 = 1568.0f;
        if (D_8012C594 == 3) {
            D_8006C258 = 0.4f;
            D_8006C284 = 0.4f;
        } else {
            D_8006C258 = 0.2f;
            D_8006C284 = 0.2f;
        }
        D_8006C264 = 0xFDDDDDDD;
        D_8006C270 = 2208.0f;
        D_8006C2C8 = 1568.0f;
    }
    for (i = 0; i < D_8006DA10; i++) {
        D_80100198[i] = D_800D5310[i];
        obj = D_80096A50[D_800D5310[i]];
        D_80100100 = &D_80094A70[i];
        D_80105F18[i] = obj;
        D_801001F4 = i;
        obj->flags &= ~D_8007F974;
        D_801067C4[i] = 1;
        if (D_800949AC != 0) {
            D_8010227C[i] = D_8015E600[i];
        } else {
            D_8010227C[i] = 2;
            D_80097124 = 0x400000;
            D_80097120 = 0x400000;
        }
        switch (D_8010227C[D_801001F4]) {
        case 0:
            D_80094960 |= 2;
            break;
        case 2:
            D_80094960 |= 8;
            break;
        default:
            D_8010227C[D_801001F4] = 1;
            D_80094960 |= 4;
            break;
        }
        D_800D52D8[D_801001F4] = D_8010227C[D_801001F4];
        D_8015E600[D_801001F4] = D_8010227C[D_801001F4];
        func_80006078(D_8006C5B8[D_8010227C[D_801001F4]], 1);
        D_8015E698[D_801001F4] = D_80102288[D_801001F4];
        D_80100100->yaw = D_80105F18[D_801001F4]->yaw + D_8015E698[D_801001F4].yaw;
        D_80100100->pitch = D_80105F18[D_801001F4]->pitch;
        func_80004644(&D_80102288[D_801001F4]);
        func_800059BC();
        func_80005D58();
        func_80043E28(func_80004420, 0xC00)[5] = D_801001F4;
    }
    func_80048F2C();
}
