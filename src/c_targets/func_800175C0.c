/* kmc-flags: -g */
#include "offroad_draw.h"

/* 800176DC is the continuation of this eight-record loop, not another entry. */
extern u32 gSkyAssetIds[];
extern u32 gSkyAssetDescs[];
extern DrawRgb8 gSkyPrimColors[];
extern u32 gSkyTexture;
extern u32 gSkyPalette;
extern DrawBlit gSkyQuads[];
extern u8 gPrimColorR;
extern u8 gPrimColorG;
extern u8 gPrimColorB;
extern u32 gSkyFillColors[];
extern float gSkyPitchScale;
extern void AssetLoad(int index, int dramOverride);
extern u32 AssetDescUnpack(const void *descriptor, u32 *secondary);

void SkyLoad(int index) {
    u32 selector = gSkyAssetIds[index];
    u32 primary;
    float scale;
    int recordIndex;
    u32 recordFlags;
    u32 oddCorner2;

    if (selector != 0xFFFFFFFFu)
        AssetLoad((int)selector, 0);
    primary = AssetDescUnpack((const void *)(unsigned long)gSkyAssetDescs[index],
                            &gSkyTexture);
    recordIndex = 0;
    recordFlags = 0x100;
    oddCorner2 = 0xAEFF;
    gSkyPalette = primary;
    gPrimColorR = gSkyPrimColors[index].r;
    gPrimColorG = gSkyPrimColors[index].g;
    gPrimColorB = gSkyPrimColors[index].b;
    for (; recordIndex < 8; recordIndex++) {
        gSkyQuads[recordIndex].flags = recordFlags;
        if (recordIndex & 1) {
            gSkyQuads[recordIndex].palette = primary + 0x20;
            gSkyQuads[recordIndex].st[0] = 0;
            gSkyQuads[recordIndex].st[1] = 0xFF;
            gSkyQuads[recordIndex].st[2] = oddCorner2;
            gSkyQuads[recordIndex].st[3] = 0xAE00;
        } else {
            gSkyQuads[recordIndex].palette = primary;
            gSkyQuads[recordIndex].st[0] = 0;
            gSkyQuads[recordIndex].st[1] = 0xFF;
            gSkyQuads[recordIndex].st[2] = 0xFFFF;
            gSkyQuads[recordIndex].st[3] = 0xFF00;
        }
    }
    gSkyQuads[8].flags = gSkyFillColors[index] | 0x1000;
    gSkyQuads[8].palette = gSkyPalette;
    scale = 0.007914570160210132598876953125f;
    gSkyPitchScale = scale;
}
