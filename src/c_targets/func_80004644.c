/* kmc-flags: -g */
/* Camera follow step for the current view slot: eases the yaw, pitch, roll,
   distance and height record toward the target (0.6 and 0.3 for distance
   and height), blends the camera angles, clamps the yaw in two-player
   modes, rebuilds the view matrix and places the eye behind the target.
   The delta updates run dist, yaw, pitch, height, roll; the slot address is
   `base + D_801001F4` through a local base, which emits the symbol load
   before the index shift (so it takes v0, as in retail). */
#include "offroad_types.h"

typedef struct {
    s32 yaw;
    s32 pitch;
    s32 roll;
    float height;
    float dist;
    float blendYaw;
    float blendPitch;
    float blendRoll;
    float scaleYaw;
    float scalePitch;
    float scaleRoll;
} Record80102288; /* 44 bytes */

typedef struct {
    s32 yaw;
    s32 pitch;
    s32 roll;
    u8 unkC[0x3C - 0xC];
    float x;
    float y;
    float z;
} Camera;

typedef struct {
    u8 unk0[0x30];
    float x;
    float y;
    float z;
    s32 yaw;
    s32 pitch;
    s32 roll;
} Object;

typedef struct {
    u32 flags;
    u8 unk4[0x2F4 - 0x4];
} Racer; /* 0x2F4 bytes */

extern s32 D_8006DA10;
extern float *D_8007F8A8;
extern Camera *D_80100100;
extern s32 D_80100198[];
extern s32 D_801001F4;
extern s32 D_8010227C[];
extern Racer D_80103BF0[];
extern Object *D_80105F18[];
extern s32 D_801067C4[];
extern Record80102288 D_8015E698[];
extern float func_800044FC(void);
extern s32 func_8002837C(float *);
extern void func_800433A4(Camera *, float *);

void func_80004644(Record80102288 *target)
{
    s32 *moving;
    s32 *base;
    s32 dyaw;
    s32 dpitch;
    s32 droll;
    float ddist;
    float dheight;
    float h;
    float tmp;
    Racer *racer;

    base = D_801067C4;
    moving = base + D_801001F4;
    if (*moving != 0) {
        dyaw = target->yaw - D_8015E698[D_801001F4].yaw;
        dpitch = target->pitch - D_8015E698[D_801001F4].pitch;
        ddist = (target->dist - D_8015E698[D_801001F4].dist) * 0.6f;
        droll = target->roll - D_8015E698[D_801001F4].roll;
        dheight = (target->height - D_8015E698[D_801001F4].height) * 0.3f;
        D_8015E698[D_801001F4].dist += ddist;
        D_8015E698[D_801001F4].yaw += dyaw;
        D_8015E698[D_801001F4].pitch += dpitch;
        D_8015E698[D_801001F4].height += dheight;
        D_8015E698[D_801001F4].roll += droll;
        *moving = (s32)ddist | (s32)dheight | dyaw | dpitch | droll;
    } else {
        D_8015E698[D_801001F4].dist = target->dist;
        D_8015E698[D_801001F4].height = target->height;
        D_8015E698[D_801001F4].yaw = target->yaw;
        D_8015E698[D_801001F4].pitch = target->pitch;
        D_8015E698[D_801001F4].roll = target->roll;
    }
    racer = &D_80103BF0[D_80100198[D_801001F4]];
    if (racer->flags & 0x30) {
        dyaw = 0;
        droll = 0;
        dpitch = 0;
    } else {
        dyaw = ((D_8015E698[D_801001F4].yaw + D_80105F18[D_801001F4]->yaw) - D_80100100->yaw) * target->scaleYaw;
        droll = ((D_8015E698[D_801001F4].roll + D_80105F18[D_801001F4]->roll) - D_80100100->roll) * target->scaleRoll;
        dpitch = ((D_8015E698[D_801001F4].pitch + D_80105F18[D_801001F4]->pitch) - D_80100100->pitch) * target->scalePitch;
    }
    tmp = (D_80100100->yaw + dyaw) * target->blendYaw + (1.0f - target->blendYaw) * D_8015E698[D_801001F4].yaw;
    D_80100100->yaw = func_8002837C(&tmp);
    tmp = (D_80100100->roll + droll) * target->blendRoll + (1.0f - target->blendRoll) * D_8015E698[D_801001F4].roll;
    D_80100100->roll = func_8002837C(&tmp);
    tmp = (D_80100100->pitch + dpitch) * target->blendPitch + (1.0f - target->blendPitch) * D_8015E698[D_801001F4].pitch;
    D_80100100->pitch = func_8002837C(&tmp);
    if (!(racer->flags & 0x30) && (u32)(D_8010227C[D_801001F4] - 1) < 2 && D_8006DA10 < 2) {
        if (D_80100100->yaw > target->yaw) {
            D_80100100->yaw = target->yaw;
        }
    }
    func_800433A4(D_80100100, D_8007F8A8);
    h = D_8015E698[D_801001F4].height + func_800044FC();
    D_80100100->x = D_8007F8A8[1] * D_8015E698[D_801001F4].dist - D_8007F8A8[2] * h + D_80105F18[D_801001F4]->x;
    D_80100100->y = D_8007F8A8[5] * D_8015E698[D_801001F4].dist - D_8007F8A8[6] * h + D_80105F18[D_801001F4]->y;
    D_80100100->z = D_8007F8A8[9] * D_8015E698[D_801001F4].dist - D_8007F8A8[10] * h + D_80105F18[D_801001F4]->z;
}
