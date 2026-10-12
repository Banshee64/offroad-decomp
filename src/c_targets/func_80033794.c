/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 *D_80106000; /* current scheduler context */
extern s32 *D_80082730;
extern s32 D_8012C268, D_80101F58, D_8012C2E0;
extern s32 D_8009615C, D_800D4264, D_80101B08;
extern s32 D_800969AC;
extern u32 D_80100130; /* text flags */
extern u8 D_80094960;
extern s32 D_80082734;
extern s32 D_800963B4, D_801021B8, D_80096410, D_80096A90;
extern char D_800877F8[], D_80087804[], D_80087814[], D_80087820[], D_8008782C[];
extern s32 D_80094A60;
extern s32 D_801033E0, D_801032EC, D_8012C20C;
extern s32 D_8006DA10;
extern s16 D_8006DA14;
extern volatile u32 D_800903BC[];
extern s32 D_80103AB4;
extern s32 D_80097168[];
extern s32 D_800949AC;
extern void func_8002FB10(s32);
extern void func_8002FDD0(s32, s32, char *);
extern void func_80030A94(s32, s32, s32);
extern void func_80034524(void);
extern s32 func_80033348(void);
extern void func_80048410(s32);
extern void func_80048408(s32, s32);
extern void func_80043EBC(u32 callback, s32 delay);

/* Race HUD task: refresh the time values, blink the status message
   (context word 6 counts down, wrapping at -20 to 20), draw the score
   lines, and finish the race (sounds, add D_80094A60 to the player's
   total, stop the task) when func_80033348 agrees after the time is up or
   the player pressed the 0x20 button. */
void func_80033794(void)
{
    D_8009615C = D_8012C268 + D_80101F58;
    D_80101B08 = (D_800D4264 - D_8009615C) * D_80082730[5] - D_8012C2E0;
    func_8002FB10(0);
    D_80100130 |= 4;
    D_80106000[6] -= D_800969AC;
    if (D_80106000[6] < -20) {
        D_80106000[6] = 20;
    }
    D_80094960 &= ~1;
    if (D_80106000[6] >= 0) {
        if (D_80082734 != 0 || D_8009615C >= D_800D4264) {
            func_8002FDD0(D_800963B4, D_801021B8, D_800877F8);
            D_80094960 |= 1;
        } else if (D_80101B08 >= 2) {
            func_8002FDD0(D_800963B4, D_801021B8, D_80087804);
        } else {
            func_8002FDD0(D_800963B4, D_801021B8, D_80087814);
        }
    }
    func_8002FDD0(D_800963B4, D_801021B8 + 35, D_80087820);
    if (D_80094A60 > 0) {
        D_801033E0 = 64;
        func_80030A94(D_800963B4, D_80096410 + D_80096A90 + 8, D_80094A60 * 10000);
    }
    D_801033E0 = 32;
    D_801032EC = D_800963B4;
    D_8012C20C = D_80096410 + D_80096A90 + 8;
    func_80034524();
    func_8002FB10(1);
    D_801033E0 = 96;
    D_80100130 |= 4;
    func_8002FDD0(D_800963B4, D_801021B8 + 75, D_8008782C);
    func_8002FB10(0);
    if (D_80082734 == 0 && D_80106000[5] < D_8009615C && func_80033348()) {
        goto finish;
    }
    if ((D_8006DA10 == 2
         && ((D_8006DA14 == 0 && (D_800903BC[0] & 0x20)) || (D_8006DA14 == 1 && (D_800903BC[1] & 0x20))))
        || (D_8006DA10 == 1 && (D_800903BC[0] & 0x20))) {
        D_800903BC[0] &= ~0x20;
        D_800903BC[1] &= ~0x20;
        if (func_80033348()) {
        finish:
            func_80048410(119);
            if (D_80103AB4 != 0) {
                func_80048410(121);
            }
            func_80048408(241, 1);
            func_80048408(174, 1);
            D_80097168[D_8006DA14] += D_80094A60;
            D_800949AC = 1;
            func_80043EBC(D_80106000[1], -1);
            return;
        }
    }
    func_80043EBC(D_80106000[1], 1);
}
