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
    u32 base, shared, placements, behaviorMap, sectionCount, timeLimit, numPaths, paths, startSection, startLineDist;
    s32 size, negative, i, j, count, extraAsset, last;
    s32 knockedBitCount;
    u32 paletteTable, sections, finishSection, finishLinePos;
    extraAsset = gTrackExtraAssets[selection];
    description = gTrackDescs[selection];
    if (extraAsset != -1)
        AssetLoad(extraAsset, 0);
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
    paletteTable = description[2];
    sections = description[3];
    count = gNumPlayers;
    gTrackObjPaletteTable = paletteTable;
    gTrackSections = sections;
    for (i = 0; i < count; i++) {
        gWindowForwardPrev[i] = gPathDirection;
        gWindowForward[i] = gPathDirection;
    }
    j = 0;
    base = gTrackSections;
    placements = description[4];
    behaviorMap = description[5];
    sectionCount = description[6];
    timeLimit = description[7];
    size = description[8];
    numPaths = description[9];
    paths = description[10];
    startSection = description[11];
    startLineDist = description[12];
    gTrackPlacements = placements;
    negative = (s32)(0U - (u32)size);
    gPathWrapLength = size;
    gTrackLengthNeg = negative;
    gObjBehaviorMap = behaviorMap;
    gTrackSectionCount = sectionCount;
    gTrackTimeLimit = timeLimit;
    gTrackHalfLength = size >> 1;
    gTrackLenNegHalf = negative >> 1;
    gNumPaths = numPaths;
    gPaths = paths;
    gTrackStartSection = startSection;
    gStartLineDist = startLineDist;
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
    finishSection = description[15];
    finishLinePos = description[16];
    knockedBitCount = description[17];
    gTrackSectionInit = description + 18;
    gPropKnockedBitCount = knockedBitCount;
    gTrackFinishSection = finishSection;
    gFinishLinePos = finishLinePos;
    for (remaining = 0; (s32)remaining < (knockedBitCount >> 5); remaining++)
        gPropKnockedBits[remaining] = 0;
    last = gTrackSectionCount;
    for (remaining = 0; (s32)remaining < last; remaining++)
        gSectionObjCountBuf[remaining] = description[18 + remaining];
    HudLoadTrackSprite(selection);
}
