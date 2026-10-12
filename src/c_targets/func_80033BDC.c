/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 unk0;
    u32 unk4;
    u8 unk8[36 - 8];
} Entry8008277C; /* 36 bytes */

extern s32 *D_80106000; /* current scheduler context */
extern s32 *D_80082730;
extern s32 D_8012C268, D_80101F58, D_8012C2E0;
extern s32 D_8009615C, D_800D4264, D_80101B08;
extern char *D_80088298;
extern char D_80087734[];
extern s32 D_80082734;
extern s32 D_800920C0;
extern s32 D_80101D58;
extern volatile u32 D_800903BC[];
extern s32 D_80097144, D_800949AC, D_8009577C;
extern s32 D_80102210;
extern u32 D_8012C350, D_8006EC14;
extern s32 D_800CF620, D_8012C33C;
extern Entry8008277C *D_8008277C;
extern s32 D_8008274C;
extern u32 D_800963B8, D_80102238;
extern s32 func_80048388(s32);
extern s32 func_80033348(void);
extern void func_80048410(s32);
extern void func_80048408(s32, s32);
extern void func_80007894(void);
extern void func_800440E8(s32, s32);
extern void func_80046C68(void);
extern void func_80043E28(void (*)(void), s32);
extern void func_80032630(void);
extern void func_80043EBC(u32 callback, s32 delay);

/* Race-state task: refresh the lap/time values (D_8009615C, D_800D4264,
   D_80101B08) and flags, and when either D_800903BC word has bit 2 set,
   ask func_80033348 whether to finish: if so, stop sounds, reset state,
   switch D_80102210 to 2, record the result and start func_80032630,
   ending this task; otherwise just clear the bits. */
void func_80033BDC(void)
{
    s32 flag;
    s32 a;
    s32 b;

    a = D_8012C268 + D_80101F58;
    b = D_80082730[8];
    D_8009615C = a;
    D_80088298 = D_80087734;
    D_800D4264 = b;
    D_80101B08 = (b - a) * D_80082730[5] - D_8012C2E0;
    flag = 0;
    if (D_80082734 == 0) {
        flag = func_80048388(26) != 0;
    }
    D_800920C0 = flag;
    D_80101D58 = -1;
    if ((D_800903BC[0] & 4) || (D_800903BC[1] & 4)) {
        if (func_80033348()) {
            func_80048410(118);
            func_80048408(241, 1);
            func_80048408(174, 1);
            D_80097144 = 0;
            D_800949AC = 0;
            D_8009577C = -1;
            if (D_80102210 == 1) {
                func_80007894();
                func_800440E8(2048, 2048);
                func_800440E8(2560, 2560);
                D_8012C350 = D_8006EC14;
            } else {
                func_800440E8(0xC000, 0xC000);
            }
            D_800903BC[0] &= ~4;
            D_800CF620 = 0;
            D_8012C33C = 0;
            D_80102210 = 2;
            D_800903BC[1] &= ~4;
            D_8008277C[D_8008274C].unk0 = 0;
            D_8008277C[D_8008274C].unk4 = (D_800963B8 << 16) | D_80102238;
            func_80046C68();
            func_80043E28(func_80032630, 0xC000);
            func_80043EBC(D_80106000[1], -1);
            return;
        }
        D_800903BC[0] &= ~4;
        D_800903BC[1] &= ~4;
    }
    func_80043EBC(D_80106000[1], 1);
}
