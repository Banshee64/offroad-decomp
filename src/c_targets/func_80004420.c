/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern s32 D_801001F4;
extern s32 D_8010227C[];
extern void (*D_8006C5E8[])(void);
extern u8 D_80094A70[]; /* 0x48-byte records */
extern u8 *D_80100100;
extern float D_80106798[];
extern s32 D_8012C210[];
extern void func_80042BD8(void *, void *, void *);
extern float func_800421A8(s32, s32 *);
extern void func_80043EBC(u32 callback, s32 delay);

void func_80004420(void)
{
    s32 i = D_80106000[5];

    D_801001F4 = i;
    D_80100100 = D_80094A70 + i * 0x48;
    D_8006C5E8[D_8010227C[i]]();
    func_80042BD8(D_80100100, D_80100100 + 0x3C, D_80100100 + 0xC);
    D_80106798[D_801001F4] = func_800421A8(*(s32 *)(D_80100100 + 4), &D_8012C210[D_801001F4]);
    func_80043EBC(D_80106000[1], 1);
}
