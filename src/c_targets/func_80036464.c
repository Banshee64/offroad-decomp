/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x64 - 0x4];
    s32 unk64;
    u8 unk68[0x2F4 - 0x68];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern u32 D_8006D9DC;
extern s32 D_800D5310[];
extern Record80103BF0 D_80103BF0[];
extern s32 D_8006E298[];
extern u32 D_800963B8;
extern s32 D_80087684[];
extern s32 func_80047FCC(s32);
extern float func_80046768(void);
extern s32 func_800476BC(s32);
extern void func_80036904(void);
extern void func_80043EBC(u32 callback, s32 delay);

#define CTX D_80106000

/* Announcer task: waits while the current voice (context word 6) plays,
   then picks the next voice line from the pending D_8006D9DC events (one
   per call, highest priority first; some only shortly after the previous
   line, context word 8) and hands it to func_80036904 (line in word 7). */
void func_80036464(void)
{
    CTX[9] -= D_800969AC;
    if (CTX[9] < 0) {
        CTX[9] = 0;
    }
    if (CTX[7] != 0) {
        if (CTX[6] != 0 && func_80047FCC(CTX[6])) {
            CTX[8] += D_800969AC;
            func_80043EBC(CTX[1], 1);
            return;
        }
        CTX[7] = 0;
    }
    if (D_80103BF0[D_800D5310[0]].flags & 8) {
        D_8006D9DC &= ~0x203;
    }
    if (D_8006D9DC == 0) {
        func_80043EBC(CTX[1], 1);
        return;
    }
    if (D_8006D9DC & 0x800) {
        D_8006D9DC &= ~0x800;
        if (CTX[8] < 180) {
            CTX[7] = 1335;
            goto play;
        }
    }
    if (D_8006D9DC & 0x1000) {
        D_8006D9DC &= ~0x1000;
        if (CTX[8] < 180) {
            CTX[7] = 1380;
            goto play;
        }
    }
    if (D_8006D9DC & 2) {
        D_8006D9DC &= ~2;
        CTX[7] = D_8006E298[CTX[5]];
        CTX[5] = (CTX[5] + 1) & 1;
        goto play;
    }
    if (D_8006D9DC & 1) {
        D_8006D9DC &= ~1;
        if (D_800963B8 < 11) {
            CTX[7] = 1263;
            goto play;
        }
    }
    if (D_8006D9DC & 8) {
        D_8006D9DC &= ~8;
        if (CTX[8] < 60) {
            CTX[7] = 1254;
            if (func_80046768() > 0.5f) {
                CTX[7] = 1389;
            }
            goto play;
        }
    }
    if (D_8006D9DC & 0x400) {
        D_8006D9DC &= ~0x400;
        CTX[7] = 1398;
        goto play;
    }
    if (D_8006D9DC & 0x10) {
        D_8006D9DC &= ~0x10;
        CTX[7] = 1407;
        goto play;
    }
    if (D_8006D9DC & 0x40) {
        D_8006D9DC &= ~0x40;
        CTX[7] = 1353;
        goto play;
    }
    if (D_8006D9DC & 0x20) {
        D_8006D9DC &= ~0x20;
        CTX[7] = 1326;
        if (func_80046768() > 0.5f) {
            CTX[7] = 1236;
        }
        goto play;
    }
    if (D_8006D9DC & 0x200) {
        D_8006D9DC &= ~0x200;
        CTX[7] = 1344;
        goto play;
    }
    if (D_8006D9DC & 0x4000) {
        D_8006D9DC &= ~0x4000;
        func_800476BC(D_80087684[D_80103BF0[D_800D5310[0]].unk64]);
        func_80043EBC(CTX[1], 1);
        return;
    }
    if (D_8006D9DC & 0x2000) {
        D_8006D9DC &= ~0x2000;
        if (CTX[8] < 60 && CTX[9] == 0) {
            CTX[7] = 1245;
            if (func_80046768() > 0.5f) {
                CTX[7] = 1362;
            }
        }
    }
play:
    CTX[8] = 0;
    if (CTX[7] != 0) {
        func_80043EBC((u32)func_80036904, 0);
    } else {
        func_80043EBC(CTX[1], 1);
    }
}
