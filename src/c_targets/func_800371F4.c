/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 minutes;
    s32 seconds;
    s32 hundredths;
} RaceTime;

typedef struct {
    u32 flags;
    s32 unk4;
    u8 unk8[0x10 - 0x8];
    s32 unk10;
    u8 unk14[0x18 - 0x14];
    void *unk18;
    u8 unk1C[0x64 - 0x1C];
    s32 place;
    u8 unk68[0x2BC - 0x68];
    s32 unk2BC;
    u8 unk2C0[0x2F4 - 0x2C0];
} Racer; /* 0x2F4 bytes */

typedef struct {
    u8 unk0[0x10];
    s32 unk10;
    s32 unk14;
} Task;

extern s32 D_8000334C;
extern s32 D_800347E8;
extern s32 D_800348B0;
extern s32 D_800362A8;
extern s32 D_80037954;
extern u32 D_8006D068;
extern u32 D_8006D9DC;
extern s32 D_8006DA10;
extern s32 D_80082734;
extern s32 D_800903D8;
extern u16 D_800907F8;
extern RaceTime D_80092944;
extern s32 D_80096178;
extern RaceTime D_800962F8;
extern s32 D_80096370;
extern u32 D_800963B8;
extern s32 D_80097148;
extern s32 D_80097184;
extern s32 D_800D52D8[];
extern s32 D_800D5310;
extern Racer *D_800D5420;
extern s32 D_801001D0;
extern RaceTime D_80101F70;
extern s32 D_80102210;
extern Racer D_80103BF0[];
extern s32 D_80105D84;
extern s32 D_80105F18[];
extern Racer *D_80105FA8[];
extern s32 D_80106010;
extern RaceTime D_8012C22C;
extern s32 D_8012C594;
extern s32 D_8015E600[];
extern int abs(int);
extern void func_80000874(Racer *);
extern void func_80007904(void);
extern s32 func_8003142C(Racer *);
extern s32 func_80037A10(void);
extern float func_80042A30(float);
extern Task *func_80043E28(void *, s32);
extern void func_80047458(s32);
extern void func_80047E28(s32, s32, s32, s32);
extern void func_800480C0(s32);
extern s32 func_80048388(s32);
extern void func_80048408(s32, s32);
extern void func_80048410(s32);
extern void func_8004D0F4(s32);

/* Racer crossing the finish line. Skips racers already finished (flag 8);
   flag 4 just finishes. The first finisher records the race time; the racer
   is moved up the standings array D_80105FA8 to the next finishing place.
   With flag 2 (apparently the player-controlled racer) this posts the
   result, spawns the result tasks and sets D_8006D9DC bits from how close
   the finish was (in hundredths of a second). Flag 0x40000000 is cleared
   at the end. */
void func_800371F4(Racer *r)
{
    Task *t;
    s32 i;
    s32 n;
    s32 delay;
    float scale;

    if (r->flags & 8) {
        return;
    }
    if (!(r->flags & 2)) {
        if (!(D_80103BF0[D_800D5310].flags & 8)) {
            D_80097148++;
        }
    }
    if (r->flags & 4) {
        r->flags |= 8;
        r->unk18 = &D_8000334C;
        return;
    }
    if (D_80106010 == 0 && (r->flags & 1)) {
        D_80106010 = 1;
        t = func_80043E28(&D_800362A8, 0xC00);
        if (t) {
            t->unk14 = 180;
        }
    }
    func_80000874(r);
    if (D_800907F8 == 0) {
        D_800D5420 = r;
        D_80101F70 = D_800962F8;
    }
    if (D_800907F8 < r->place) {
        for (n = r->place - 1; n >= D_800907F8; n--) {
            D_80105FA8[n]->place++;
            D_80105FA8[n + 1] = D_80105FA8[n];
        }
        D_80105FA8[D_800907F8] = r;
        r->place = D_800907F8;
    }
    r->flags |= 8;
    r->unk2BC = 0;
    D_800907F8++;
    if (r->flags & 2) {
        func_80047E28(0, 0, 0, func_8003142C(r));
        func_800480C0(func_8003142C(r));
        func_80048410(D_8012C594 * 4 + 0xB5);
        D_80092944 = D_800962F8;
        D_80096370 = D_8012C594;
        D_80097184 = func_80037A10();
        if (D_80097184 != -1) {
            t = func_80043E28(&D_800347E8, 0xC01);
            if (t) {
                t->unk14 = 20;
            }
        }
        func_80043E28(&D_80037954, 0x2801)->unk10 = 2;
        func_80007904();
        D_8006D068 &= 0xBF8DFFFF;
        if (D_800D5420 != &D_80103BF0[D_800D5310]) {
            func_80047458(6);
            n = ((D_80092944.minutes * 60 + D_80092944.seconds) * 100 + D_80092944.hundredths);
            n -= ((D_8012C22C.minutes * 60 + D_8012C22C.seconds) * 100 + D_8012C22C.hundredths);
            n = (n < 0) ? -n : n;
            if (n < 71) {
                if (r->place == 1) {
                    if (n < 31) {
                        D_8006D9DC |= 0x10;
                    } else if (n < 51) {
                        D_8006D9DC |= 0x20;
                    } else {
                        D_8006D9DC |= 0x40;
                    }
                } else {
                    D_8006D9DC |= 0x40;
                }
            }
        } else {
            D_8006D9DC |= 0x400;
            func_80047458(3);
            delay = 20;
            D_800903D8 = delay;
            func_80048410(D_8012C594 * 4 + 0xB6);
            func_80048410(r->unk4 + 0xA4);
            if (D_80105D84 != 0) {
                n = func_80048388(0x82) + 1;
                func_80048408(0x82, n);
                scale = n * 100.0f;
                func_80048408(0x83, (s32)(scale * func_80042A30(func_80048388(0x89))));
                n = func_80048388(0x29);
                if (D_80082734 == 0 && n != 0 && D_80105D84 >= n) {
                    D_801001D0 = 1;
                    t = func_80043E28(&D_800348B0, 0xC01);
                    if (t) {
                        t->unk14 = delay;
                    }
                }
            }
        }
    } else if (D_800D5420 == &D_80103BF0[D_800D5310] && r->place == 1) {
        n = ((D_800962F8.minutes * 60 + D_800962F8.seconds) * 100 + D_800962F8.hundredths);
        n -= ((D_80092944.minutes * 60 + D_80092944.seconds) * 100 + D_80092944.hundredths);
        if (n < 31) {
            D_8006D9DC |= 0x10;
        } else if (n < 60) {
            D_8006D9DC |= 0x20;
        }
    }
    r->unk18 = &D_8000334C;
    r->flags &= ~0x40000000;
    for (i = 0; i < D_8006DA10; i++) {
        if (r->unk10 == D_80105F18[i]) {
            D_8015E600[i] = D_800D52D8[i];
            func_8004D0F4(i);
        }
    }
    if (D_80102210 == 1) {
        D_80096178 = 0;
        if (r->unk10 == D_80105F18[0] && D_800963B8 >= 4) {
            D_800963B8 = 3;
        }
    }
    D_8012C22C = D_800962F8;
}
