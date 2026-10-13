/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    s32 angle[3];
    u8 unkC[0x3C - 0xC];
    Vec3f pos;
} Camera;

typedef struct {
    u32 flags;
    u8 unk4[0x8 - 0x4];
    s32 unk8;
    u8 unkC[0x34 - 0xC];
    s32 key;
    u8 unk38[0x50 - 0x38];
    s32 distance;
    u8 unk54[0x58 - 0x54];
    float unk58;
    float unk5C;
    u8 unk60[0x70 - 0x60];
    Vec3f pos;
    Vec3f vel;
    u8 unk88[0x94 - 0x88];
    float angle[3];
    u8 unkA0[0x2F4 - 0xA0];
} Record80096AA0; /* 0x2F4 bytes */

extern s32 D_801001F4;
extern Camera *D_80100100;
extern Record80096AA0 D_80096AA0[];
extern Vec3f D_80105F00[];
extern s32 D_800971D4[];
extern s32 D_800970BC[];
extern s32 D_801001A0[];
extern s32 D_80105978[];
extern s32 D_801067A4;
extern void func_80000470(Record80096AA0 *);
extern void func_80000A94(Record80096AA0 *);
extern float func_800004C0(Record80096AA0 *);
extern float func_8000067C(Record80096AA0 *, s32 *, s32 *);
extern s32 func_80048CA4(float, float, s32);
extern void func_80005B9C(void);

/* Refresh the current player's camera record from the camera: position,
   velocity since last frame (D_80105F00), angles, path state (via
   func_80000470/80000A94/800004C0/8000067C), distance and lookup key,
   then remember the camera position for the next frame. */
void func_80005D58(void)
{
    D_80096AA0[D_801001F4].flags = 12;
    D_80096AA0[D_801001F4].unk8 = -1;
    D_80096AA0[D_801001F4].pos = D_80100100->pos;
    D_80096AA0[D_801001F4].vel.x = D_80100100->pos.x - D_80105F00[D_801001F4].x;
    D_80096AA0[D_801001F4].vel.y = D_80100100->pos.y - D_80105F00[D_801001F4].y;
    D_80096AA0[D_801001F4].vel.z = D_80100100->pos.z - D_80105F00[D_801001F4].z;
    D_80096AA0[D_801001F4].angle[0] = D_80100100->angle[0];
    D_80096AA0[D_801001F4].angle[1] = D_80100100->angle[1];
    D_80096AA0[D_801001F4].angle[2] = D_80100100->angle[2];
    func_80000470(&D_80096AA0[D_801001F4]);
    func_80000A94(&D_80096AA0[D_801001F4]);
    D_80096AA0[D_801001F4].unk5C = func_800004C0(&D_80096AA0[D_801001F4]);
    D_80096AA0[D_801001F4].unk58 = func_8000067C(&D_80096AA0[D_801001F4], &D_800971D4[D_801001F4], &D_800970BC[D_801001F4]);
    D_801001A0[D_801001F4] = D_80096AA0[D_801001F4].distance;
    D_80096AA0[D_801001F4].key = func_80048CA4(D_80100100->pos.x, D_80100100->pos.z,
                                               D_80096AA0[D_801001F4].key);
    if (D_80096AA0[D_801001F4].flags & 0x100) {
        D_80105978[D_801001F4] = D_801067A4 ^ 1;
    } else {
        D_80105978[D_801001F4] = D_801067A4;
    }
    func_80005B9C();
    D_80105F00[D_801001F4] = D_80100100->pos;
}
