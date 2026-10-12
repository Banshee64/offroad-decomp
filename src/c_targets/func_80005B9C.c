/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

/* Part of a 0x2F4-byte per-player record; the true record start is
   unknown, so this view begins at the first field used here. */
typedef struct {
    s32 from;
    s32 to;
    u8 unk8[0x14 - 0x8];
    s32 unk14;
    s32 unk18;
    float unk1C;
    float blend;
    u8 unk24[0x2F4 - 0x24];
} Record80096ADC;

extern s32 D_801001F4;
extern Record80096ADC D_80096ADC[];
extern u8 *D_801038B0;
extern Vec3f *D_80095780;
extern Vec3f *D_8009040C;
extern float D_801033F0[];
extern u8 *D_80100100;
extern float func_80042A30(float);

/* Interpolate a height between the player's current path nodes (from/to)
   using the D_80095780 and D_8009040C node pairs, then ease the player's
   D_801033F0 entry 33% towards field 0x40 of D_80100100 minus it. */
void func_80005B9C(void)
{
    s32 from = D_80096ADC[D_801001F4].from;
    s32 to = D_80096ADC[D_801001F4].to;
    s32 *dist = *(s32 **)(D_801038B0 + 0x3C);
    float inv = func_80042A30((float)(dist[to] - dist[from]));
    float hFrom;
    float hTo;
    float h;

    hFrom = D_80096ADC[D_801001F4].blend * (D_8009040C[from].y - D_80095780[from].y) + D_80095780[from].y;
    hTo = D_80096ADC[D_801001F4].blend * (D_8009040C[to].y - D_80095780[to].y) + D_80095780[to].y;
    h = (float)(D_80096ADC[D_801001F4].unk18 - D_80096ADC[D_801001F4].unk14) * inv * (hTo - hFrom) + hFrom;
    D_801033F0[D_801001F4] = D_801033F0[D_801001F4] * 0.67f + (*(float *)(D_80100100 + 0x40) - h) * 0.33f;
}
