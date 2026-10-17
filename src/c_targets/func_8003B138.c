/* kmc-flags: -g */
/* Player engine/surface sound update. Each surface-priority pair is read
   into pa/pb on its own lines: that keeps the first pair's table loads in
   symbol+offset form and puts the table base in a register for the
   second pair, as in retail. k holds the second surface of each pair, and
   the wheel-flag masks are built two-address. Retail's 'vol2 = -vol1' bug
   is reproduced deliberately. */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 pad4[0x48 - 4];
    s32 surface;
    u8 pad4C[0x68 - 0x4C];
} Wheel; /* 0x68 bytes */

typedef struct {
    s32 flags;
    u8 pad4[12];
} Cell; /* 16 bytes */

typedef struct {
    u8 pad0[2];
    s16 id;
    u8 pad4[12];
} Voice; /* 16 bytes */

typedef struct Player Player;
struct Player {
    u32 flags;
    u8 pad4[0x24];
    float unk28;
    s32 unk2C;
    u8 pad30[0x4];
    s32 cell;
    u8 pad38[0x48];
    float unk80;
    u8 pad84[0x14];
    float unk98;
    u8 pad9C[0x2C];
    s32 unkC8;
    u8 padCC[0x14];
    float unkE0;
    u8 padE4[0x4];
    float unkE8;
    u8 padEC[0x4];
    float speed;
    u8 padF4[0x4];
    s32 unkF8;
    u8 padFC[0x8];
    s32 unk104;
    u8 pad108[0x10];
    Wheel wheel[4];
    u8 pad2B8[0x4];
    s32 unk2BC;
    u8 pad2C0[0x34];
}; /* 0x2F4 bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x4];
    u32 callback;
    u8 pad8[0xC];
    s32 player;
    s32 timer;
    s32 voice1;
    s32 id1;
    s32 vol1;
    s32 voice2;
    s32 id2;
    s32 vol2;
}; /* 0x34 bytes */

extern Ctx *D_80106000; /* current scheduler context */
extern Player D_80103BF0[];
extern s32 D_800D5310[];
extern s32 D_80102210, D_80103898, D_8006D9DC, D_800969AC;
extern u32 D_80103A60;
extern s32 D_8006E960[]; /* surface priority */
extern signed char D_80087338[];
extern s32 D_8006E928[], D_8006E8F0[], D_8006E880[], D_8006E8B8[];
extern Cell *D_80103AFC;
extern Voice *D_80081830;
extern u32 func_80046814(s32);
extern void func_80048068(s32);
extern s32 func_80047694(s32, s32);
extern s32 func_800476BC(s32);
extern void func_80046EE0(s32, s32);
extern void func_80043EBC(u32 callback, s32 delay);

void func_8003B138(void)
{
    s32 i = D_80106000->player;
    Player *p = &D_80103BF0[D_800D5310[i]];
    s32 snd1 = 0;
    s32 snd2 = 0;
    float vol1;
    float vol2;
    s32 rear;
    s32 front;
    u32 fl;
    u32 rl;
    float d;
    s32 pa;
    s32 k;
    s32 pb;

    if (D_80102210 == 4) {
        goto play;
    }
    if (!(p->flags & 0x20)) {
        if (p->unk80 >= 0.0f) {
            if (p->unk104 > D_80103898) {
                D_80103A60 += p->unk104 - D_80103898;
                D_80103898 = p->unk104;
            }
        } else if (D_80103A60 != 0) {
            if (func_80046814(20) < D_80103A60) {
                D_8006D9DC |= 8;
            }
            D_80103A60 = 0;
        }
    }
    rear = p->wheel[2].surface;
    k = p->wheel[3].surface;
    pa = D_8006E960[rear];
    pb = D_8006E960[k];
    if (pa < pb) {
        rear = k;
    }
    front = p->wheel[0].surface;
    k = p->wheel[1].surface;
    pa = D_8006E960[front];
    pb = D_8006E960[k];
    if (pa < pb) {
        front = k;
    }
    fl = p->wheel[0].flags;
    fl |= p->wheel[1].flags;
    rl = p->wheel[2].flags;
    rl |= p->wheel[3].flags;
    if (p->unk2BC >= 91) {
        rl |= 0x10;
    }
    if (!(p->unkC8 & 0xC)) {
        rl &= ~0x3C;
    }
    if (!(p->unkC8 & 3)) {
        fl &= ~0x3C;
    }
    if (p->speed > 7.82222223f && !(p->flags & 8)) {
        if (p->unkC8 != 0) {
            if (rear == 6 || front == 6) {
                vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
                snd2 = 897;
            }
            if (rear == 2 || front == 2) {
                vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
                snd2 = 933;
            }
            if (!((rl | fl) & 0x10)) {
                if (D_80087338[rear] != 0) {
                    vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
                    snd2 = D_8006E928[rear];
                } else if (D_80087338[front] != 0) {
                    vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
                    snd2 = D_8006E928[front];
                }
            }
        }
        if (D_80103AFC[p->cell].flags & 2) {
            vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
            snd2 = 915;
            if (p->unkC8 == 0) {
                vol2 *= 0.5f;
            }
        }
    }
    if (p->unk2C == -1 && p->unkC8 != 0) {
        snd2 = 951;
        vol2 = 1.0f;
    }
    if ((fl & 0x3C) || (rl & 0x3C)) {
        if (p->unkE8 > 0.782222211f) {
            if (rl & 0x10) {
                snd1 = D_8006E8F0[rear];
                vol1 = 1.0f;
            }
            if (fl & 4) {
                vol1 = p->speed * 0.0036525426f + 0.5f;
                snd1 = D_8006E880[front];
                if (vol1 > 1.0f) {
                    vol1 = 1.0f;
                }
            }
            if (rl & 4) {
                vol1 = p->speed * 0.0036525426f + 0.5f;
                snd1 = D_8006E880[rear];
                if (vol1 > 1.0f) {
                    vol1 = 1.0f;
                }
            }
        }
    }
    if (p->unk28 > 0.850000024f) {
        if (p->unkE0 < -0.0109999999f) {
            snd1 = D_8006E8B8[rear];
            vol1 = 1.0f;
        }
    }
    if ((rl & 0x3C) && (fl & 0x3C)) {
        d = p->unk98 - p->unkF8;
        if (d < 0.0f ? -d > 536870912.0f : d > 536870912.0f) {
            vol1 = p->speed * 0.5f * 0.0036525426f + 0.5f;
            snd1 = 75;
        }
    }
    if ((D_80106000->timer -= D_800969AC) < 0) {
        D_80106000->timer = 0;
    }
play:
    if (snd1 != 0) {
        if (snd1 != D_80106000->id1) {
            if (D_80106000->voice1 != 0 && D_80106000->id1 == D_80081830[D_80106000->voice1].id) {
                func_80048068(D_80106000->voice1);
            }
            D_80106000->voice1 = func_80047694(snd1, i);
        }
        if (D_80106000->voice1 != 0) {
            D_80106000->id1 = D_80081830[D_80106000->voice1].id;
        } else {
            D_80106000->id1 = 0;
        }
        if (snd1 == D_80106000->id1) {
            D_80106000->timer = 10;
            if (vol1 < 0.0f) {
                vol1 = -vol1;
            }
            if (vol1 > 1.0f) {
                vol1 = 1.0f;
            }
            D_80106000->vol1 = vol1 * 128.0f + 64.0f;
            func_80046EE0(D_80106000->voice1, D_80106000->vol1);
        } else {
            D_80106000->voice1 = 0;
            D_80106000->id1 = 0;
            D_80106000->vol1 = 255;
        }
    } else if (D_80106000->voice1 != 0 && D_80106000->timer == 0) {
        if (D_80106000->id1 == D_80081830[D_80106000->voice1].id) {
            func_80048068(D_80106000->voice1);
        }
        D_80106000->voice1 = 0;
        D_80106000->id1 = 0;
        D_80106000->vol1 = 255;
    }
    if (snd2 != 0) {
        if (snd2 != D_80106000->id2) {
            if (D_80106000->voice2 != 0 && D_80106000->id2 == D_80081830[D_80106000->voice2].id) {
                func_80048068(D_80106000->voice2);
            }
            D_80106000->voice2 = func_800476BC(snd2);
        }
        if (D_80106000->voice2 != 0) {
            D_80106000->id2 = D_80081830[D_80106000->voice2].id;
        } else {
            D_80106000->id2 = 0;
        }
        if (snd2 == D_80106000->id2) {
            if (vol2 < 0.0f) {
                vol2 = -vol1; /* sic: retail negates vol1 here */
            }
            if (vol2 > 1.0f) {
                vol2 = 1.0f;
            }
            D_80106000->vol2 = vol2 * 128.0f + 127.0f;
            func_80046EE0(D_80106000->voice2, D_80106000->vol2);
        } else {
            D_80106000->voice2 = 0;
            D_80106000->id2 = 0;
            D_80106000->vol2 = 255;
        }
    } else if (D_80106000->voice2 != 0) {
        if (D_80106000->id2 == D_80081830[D_80106000->voice2].id) {
            func_80048068(D_80106000->voice2);
        }
        D_80106000->voice2 = 0;
        D_80106000->id2 = 0;
        D_80106000->vol2 = 255;
    }
    func_80043EBC(D_80106000->callback, 1);
}
