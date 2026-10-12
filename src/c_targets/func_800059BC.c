/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 unk0[0x4];
    s32 count;
    Vec3f *points;
    u8 unkC[0x3C - 0xC];
    s32 *distances;
    s32 base;
} Path;

/* Part of a 0x2F4-byte per-player record; the true record start is
   unknown, so this view begins at the first field used here. */
typedef struct {
    u32 unk0;
    Path *path;
    s32 from;
    s32 to;
    u8 unk10[0x1C - 0x10];
    s32 distance;
    u8 unk20[0x2F4 - 0x20];
} Record80096AD4;

extern s32 D_801001F4;
extern s32 D_800D52D4;
extern Path **D_80103BB0;
extern u8 *D_80100100;
extern Record80096AD4 D_80096AD4[];
extern s32 D_801067A4;
extern s32 D_801001A0[];
extern u32 D_800CF60C[];

/* Find the path node (1 .. count - 3, over all D_800D52D4 paths) nearest
   to D_80100100's x/z and make it the current player's `to` node, with
   `from` one step back (or forward when D_801067A4 is not 1). Then set
   the player's distance from the path's table and copy it to
   D_801001A0. */
void func_800059BC(void)
{
    float best = 99999997952.0f;
    s32 k;
    Path *bestPath = 0;
    s32 j;
    float dx;
    float dz;
    float d;
    Path *path;
    s32 count = D_800D52D4;

    for (k = 0; k < count; k++) {
        path = D_80103BB0[k];
        for (j = 1; j < path->count - 2; j++) {
            dx = *(float *)(D_80100100 + 0x3C) - path->points[j].x;
            dz = *(float *)(D_80100100 + 0x44) - path->points[j].z;
            d = dx * dx + dz * dz;
            if (d < best) {
                D_80096AD4[D_801001F4].to = j;
                best = d;
                bestPath = path;
            }
        }
    }
    D_80096AD4[D_801001F4].path = bestPath;
    if (D_801067A4 == 1) {
        D_80096AD4[D_801001F4].from = D_80096AD4[D_801001F4].to - 1;
    } else {
        D_80096AD4[D_801001F4].from = D_80096AD4[D_801001F4].to + 1;
    }
    D_801001A0[D_801001F4] = D_80096AD4[D_801001F4].distance =
        bestPath->distances[D_80096AD4[D_801001F4].from] + bestPath->base;
    D_80096AD4[D_801001F4].unk0 = D_800CF60C[D_801001F4];
}
