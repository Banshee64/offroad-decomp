/* kmc-flags: -g */
#include "offroad_track.h"

extern s32 gTrackExtraAssets[], gTrackAssets[];
extern TrackDesc *gTrackDescs[];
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
    TrackDesc *description;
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
    assets = description->sheets;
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
    paletteTable = description->paletteTable;
    sections = description->sections;
    count = gNumPlayers;
    gTrackObjPaletteTable = paletteTable;
    gTrackSections = sections;
    for (i = 0; i < count; i++) {
        gWindowForwardPrev[i] = gPathDirection;
        gWindowForward[i] = gPathDirection;
    }
    j = 0;
    base = gTrackSections;
    placements = description->placements;
    behaviorMap = description->behaviorMap;
    sectionCount = description->sectionCount;
    timeLimit = description->timeLimit;
    size = description->length;
    numPaths = description->numPaths;
    paths = description->paths;
    startSection = description->startSection;
    startLineDist = description->startLineDist;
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
        shared = description->startSection;
        gPlayerSectionId[j] = shared;
        gWindowBackEndId[j] = shared;
        gWindowAheadEndId[j] = shared;
        shared = base + (description->startSection << 4);
        gWindowBackEnd[j] = shared;
        gWindowAheadEnd[j] = shared;
        gPlayerSection[j] = shared;
        gWindowBackCount[j] = 0;
        gWindowAheadCount[j] = 0;
    } while (++j < 2);
    gTrackStartCamPos[0] = description->startCamPos[0];
    gTrackStartCamPos[1] = description->startCamPos[1];
    finishSection = description->finishSection;
    finishLinePos = description->finishLinePos;
    knockedBitCount = description->knockedBitCount;
    gTrackSectionInit = description->sectionInit;
    gPropKnockedBitCount = knockedBitCount;
    gTrackFinishSection = finishSection;
    gFinishLinePos = finishLinePos;
    for (remaining = 0; (s32)remaining < (knockedBitCount >> 5); remaining++)
        gPropKnockedBits[remaining] = 0;
    last = gTrackSectionCount;
    for (remaining = 0; (s32)remaining < last; remaining++)
        gSectionObjCountBuf[remaining] = description->sectionInit[remaining];
    HudLoadTrackSprite(selection);
}
