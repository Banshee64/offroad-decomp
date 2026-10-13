/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *D_80106000; /* current scheduler context */
extern u32 D_8007F96C;
extern s32 D_800969AC;
extern s32 *D_80082784;
extern s32 D_8006D464;
extern s32 D_80096984;
extern s32 D_80101B1C;
extern u8 *D_80105FA4[];
extern void func_8004C658(u32 *);
extern float func_8004239C(s32, float *);
extern float func_8003DA6C(float, float, u32 *, s32, u32 *, u32 *);
extern s32 func_8003E38C(s32, s32, s32, s32);
extern void func_80043EBC(u32 callback, s32 delay);

#define CTX D_80106000
#define OBJ ((u32 *)D_80106000[5])
#define OBJF ((float *)D_80106000[5])

/* Scheduler task moving its object (context word 5) along its heading at
   62.58 units per tick (distance in context word 8) over the ground,
   easing its height towards the ground (a quarter of the gap when within
   160), keeping its cell counts and ground slot current; frees the object
   while its cell (context word 7) is below the last one of the
   D_80105FA4 entry for D_80101B1C. */
void func_8002E7C8(void)
{
    float speed = 62.5777779f;
    float *model = (float *)OBJ[21];
    float c;
    float s;
    float h;
    float y;

    CTX[8] = (s32)((float)(s32)CTX[8] + (float)D_800969AC * speed);
    s = func_8004239C(OBJ[16], &c);
    OBJF[12] += s * (float)D_800969AC * speed;
    OBJF[14] += c * (float)D_800969AC * speed;
    if ((s32)CTX[7] < *(s32 *)(D_80105FA4[D_80101B1C] + 0x34) - 1) {
        OBJ[5] &= ~D_8007F96C;
        OBJ[22] = 0;
        func_8004C658(OBJ);
        func_80043EBC(CTX[1], -1);
        return;
    }
    D_80082784[CTX[7]]--;
    y = func_8003DA6C(OBJF[12], OBJF[14], &CTX[7], D_8006D464, &CTX[9], &CTX[10]);
    if (y != 1.17549421e-38f) {
        h = OBJF[13];
        y = y - model[2] * 0.5f - h;
        if ((-160.0f < y) & (y < 160.0f)) {
            OBJF[13] = h + y * 0.25f;
        } else {
            OBJF[13] = h + y;
        }
        OBJ[2] = func_8003E38C(CTX[9], D_80096984, CTX[7], OBJ[2]);
        OBJ[8] = ((u32 *)CTX[9])[2];
    }
    OBJ[6] &= 0xFF00FFFF;
    OBJ[6] |= CTX[7] << 16;
    D_80082784[CTX[7]]++;
    func_80043EBC(CTX[1], 1);
}
