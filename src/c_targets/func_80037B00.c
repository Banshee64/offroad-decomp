/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 car;
    float chance;
} CarChance;

typedef struct {
    u8 unk0[3];
    u8 car;
} CarSlot;

extern s32 D_8006D9E8[];
extern s32 D_8006D9EC;
extern s32 D_8006DA10;
extern CarChance D_8006E2A0[][4][3];
extern CarSlot D_800876B4[];
extern s32 D_800959B0[];
extern s32 D_80096168;
extern s32 D_8009616C;
extern s32 D_80101B1C;
extern s32 D_80105D84;
extern s32 D_8012C594;
extern s32 func_800119FC(void);
extern void func_80037E3C(s32 *, u8);
extern void func_80046700(s32);
extern float func_800468B8(void);

/* Choose the computer opponents' cars: mark the player cars (one, or two in
   mode 2) as taken, roll a car for each remaining class from the course's
   cumulative chance table, then assign the picks to the other racers
   (alternating two picks when the two players differ, otherwise cycling
   three) and flag them when D_80105D84 is set. The modulus is held in a
   variable, so retail divides by a register. */
void func_80037B00(void)
{
    s32 picks[4];
    s32 used;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    float r;
    u8 car;
    CarSlot *slots;

    slots = D_800876B4;
    func_80046700(func_800119FC());
    car = slots[D_80096168].car;
    used = 0;
    func_80037E3C(&used, car);
    if (D_8006DA10 == 2) {
        func_80037E3C(&used, slots[D_8009616C].car);
    }
    n = 0;
    for (i = 0; i < 4; i++) {
        if (!((used >> i) & 1)) {
            r = func_800468B8();
            j = 0;
            while (D_8006E2A0[D_8012C594][i][j].chance < r) {
                j++;
            }
            picks[n++] = D_8006E2A0[D_8012C594][i][j].car;
        }
    }
    if (D_8006DA10 == 2 && D_8006D9E8[0] != D_8006D9EC) {
        i = 2;
        n = 1;
        for (k = 2; k < D_80101B1C; k++) {
            D_8006D9E8[k] = picks[n % i];
            if (D_80105D84 != 0) {
                D_800959B0[k] |= 0x08000000;
            }
            n += (k % i == 0);
        }
    } else {
        i = 3;
        for (k = D_8006DA10; k < D_80101B1C; k++) {
            D_8006D9E8[k] = picks[k % i];
            if (D_80105D84 != 0) {
                D_800959B0[k] |= 0x08000000;
            }
        }
    }
}
