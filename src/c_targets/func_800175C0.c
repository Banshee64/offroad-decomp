/* kmc-flags: -g */
#include "offroad_types.h"

/* 800176DC is the continuation of this eight-record loop, not another entry. */
extern u32 gSkyAssetIds[];
extern u32 gSkyAssetDescs[];
typedef struct PreloadTriplet {
    u8 first, second, third;
} PreloadTriplet;
extern PreloadTriplet gSkyPrimColors[];
extern u32 gSkyTexture;
extern u32 gSkyPalette;
/* Observed 0x3c-byte stride; untouched fields retain their existing contents. */
typedef struct PreloadRecord {
    u32 flags, palette;
    u32 untouched08[8];
    u32 word28, word2C, word30, word34, word38;
} PreloadRecord;
extern PreloadRecord gSkyQuads[];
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
    u32 oddColor;

    if (selector != 0xFFFFFFFFu)
        AssetLoad((int)selector, 0);
    primary = AssetDescUnpack((const void *)(unsigned long)gSkyAssetDescs[index],
                            &gSkyTexture);
    recordIndex = 0;
    recordFlags = 0x100;
    oddColor = 0xAEFF;
    gSkyPalette = primary;
    gPrimColorR = gSkyPrimColors[index].first;
    gPrimColorG = gSkyPrimColors[index].second;
    gPrimColorB = gSkyPrimColors[index].third;
    for (; recordIndex < 8; recordIndex++) {
        gSkyQuads[recordIndex].flags = recordFlags;
        if (recordIndex & 1) {
            gSkyQuads[recordIndex].palette = primary + 0x20;
            gSkyQuads[recordIndex].word28 = 0;
            gSkyQuads[recordIndex].word2C = 0xFF;
            gSkyQuads[recordIndex].word30 = oddColor;
            gSkyQuads[recordIndex].word34 = 0xAE00;
        } else {
            gSkyQuads[recordIndex].palette = primary;
            gSkyQuads[recordIndex].word28 = 0;
            gSkyQuads[recordIndex].word2C = 0xFF;
            gSkyQuads[recordIndex].word30 = 0xFFFF;
            gSkyQuads[recordIndex].word34 = 0xFF00;
        }
    }
    gSkyQuads[8].flags = gSkyFillColors[index] | 0x1000;
    gSkyQuads[8].palette = gSkyPalette;
    scale = 0.007914570160210132598876953125f;
    gSkyPitchScale = scale;
}
