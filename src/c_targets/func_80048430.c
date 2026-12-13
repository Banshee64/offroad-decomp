/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gTrackExtraAssets[], gTrackAssets[];
extern u32 *gTrackDescs[];
extern void AssetLoad(s32, s32), HudLoadTrackSprite(s32);
extern u32 AssetDescUnpack(u32, u32 *);
extern u32 gTrackObjImageBase, gTrackObjPaletteBase, gTrackObjPaletteTable, gTrackSections;
extern s32 gNumPlayers;
extern u32 gPathDirection, gWindowForward[], gWindowForwardPrev[];
extern u32 gTrackPlacements, gObjBehaviorMap, gTrackTimeLimit;
extern s32 gTrackSectionCount, gPathWrapLength, gTrackLengthNeg, gTrackHalfLength, gTrackLenNegHalf;
extern u32 gNumPaths, gPaths, gTrackStartSection, gStartLineDist;
extern u32 gWindowBackCount[], gWindowAheadCount[], gPlayerSectionId[], gWindowBackEndId[];
extern u32 gWindowAheadEndId[], gWindowBackEnd[], gWindowAheadEnd[], gPlayerSection[];
extern u32 gTrackStartCamPos[2], gTrackFinishSection, gFinishLinePos; /* gTrackStartCamPos[1] is D_80102324 */
extern s32 gPropKnockedBitCount;
extern u32 *gTrackSectionInit;
extern u32 gPropKnockedBits[], gSectionObjCountBuf[];

/* Apply descriptor `selection`: load its two asset lists, then copy its fields into the globals. */
void TrackLoad(s32 selection)
{
    u32 *description;
    u32 *assets;
    u32 remaining;
    u32 pending;
    u32 base, shared, field4, v4, v5, v6, v7, v8, v9, v10;
    s32 size, negative, i, j, count, resource, last;
    s32 words;
    u32 first, second, field15, field16;
    resource = gTrackExtraAssets[selection];
    description = gTrackDescs[selection];
    if (resource != -1)
        AssetLoad(resource, 0);
    AssetLoad(gTrackAssets[selection], 0);
    assets = (u32 *)(unsigned long)description[1];
    pending = *assets++;
    while (pending != 0) {
        gTrackObjPaletteBase = AssetDescUnpack(assets[0], &gTrackObjImageBase);
        assets++;
        pending--;
    }
    remaining = *assets++;
    while (remaining != 0) {
        gTrackObjPaletteBase = AssetDescUnpack(assets[0], &gTrackObjImageBase);
        assets++;
        remaining--;
    }
    first = description[2];
    second = description[3];
    count = gNumPlayers;
    gTrackObjPaletteTable = first;
    gTrackSections = second;
    for (i = 0; i < count; i++) {
        gWindowForwardPrev[i] = gPathDirection;
        gWindowForward[i] = gPathDirection;
    }
    j = 0;
    base = gTrackSections;
    field4 = description[4];
    v4 = description[5];
    v5 = description[6];
    v6 = description[7];
    size = description[8];
    v7 = description[9];
    v8 = description[10];
    v9 = description[11];
    v10 = description[12];
    gTrackPlacements = field4;
    negative = (s32)(0U - (u32)size);
    gPathWrapLength = size;
    gTrackLengthNeg = negative;
    gObjBehaviorMap = v4;
    gTrackSectionCount = v5;
    gTrackTimeLimit = v6;
    gTrackHalfLength = size >> 1;
    gTrackLenNegHalf = negative >> 1;
    gNumPaths = v7;
    gPaths = v8;
    gTrackStartSection = v9;
    gStartLineDist = v10;
    do {
        shared = description[11];
        gPlayerSectionId[j] = shared;
        gWindowBackEndId[j] = shared;
        gWindowAheadEndId[j] = shared;
        shared = base + (description[11] << 4);
        gWindowBackEnd[j] = shared;
        gWindowAheadEnd[j] = shared;
        gPlayerSection[j] = shared;
        gWindowBackCount[j] = 0;
        gWindowAheadCount[j] = 0;
    } while (++j < 2);
    gTrackStartCamPos[0] = description[13];
    gTrackStartCamPos[1] = description[14];
    field15 = description[15];
    field16 = description[16];
    words = description[17];
    gTrackSectionInit = description + 18;
    gPropKnockedBitCount = words;
    gTrackFinishSection = field15;
    gFinishLinePos = field16;
    for (remaining = 0; (s32)remaining < (words >> 5); remaining++)
        gPropKnockedBits[remaining] = 0;
    last = gTrackSectionCount;
    for (remaining = 0; (s32)remaining < last; remaining++)
        gSectionObjCountBuf[remaining] = description[18 + remaining];
    HudLoadTrackSprite(selection);
}
