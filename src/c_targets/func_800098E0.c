/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x70];
    float x;
    float unk74;
    float z;
    u8 unk7C[0xF0 - 0x7C];
    float unkF0;
    u8 unkF4[0xF8 - 0xF4];
    s32 angle;
    u8 unkFC[0x2C0 - 0xFC];
    s32 unk2C0;
} Racer800098E0;

extern float D_800880F0;
extern float D_800880F4;
extern float D_800880F8;
extern float D_800880FC;
extern float D_80088100;
extern s32 func_800426E8(float, float);
extern float func_800421A8(s32, float *);

/* Compare the direction from b to a with b's heading and return 1 when
   they are within ~22.5 degrees (|cos| > 0.9239, ahead or behind), else 0.
   Returns 0 when a's word 0x2C0 is set, or when b faces away from a and
   their field 0xF0 values are less than 39.1 apart. */
s32 func_800098E0(Racer800098E0 *a, Racer800098E0 *b)
{
    s32 n = 0;

    if (a->unk2C0 != 0) {
        goto fail;
    }
    D_80088100 = a->unkF0 - b->unkF0;
    D_800880F0 = func_800421A8(func_800426E8(a->x - b->x, a->z - b->z), &D_800880F4);
    D_800880F8 = func_800421A8(b->angle, &D_800880FC);
    D_800880F0 = D_800880F0 * D_800880F8 + D_800880F4 * D_800880FC;
    if (D_800880F0 < 0.0f) {
        if ((D_80088100 = (D_80088100 < 0.0f) ? -D_80088100 : D_80088100) < 39.1111107f) {
        fail:
            return 0;
        }
    }
    if ((D_800880F0 < 0.0f) ? (0.9239f < -D_800880F0) : (0.9239f < D_800880F0)) {
        n++;
    }
    return n;
}
