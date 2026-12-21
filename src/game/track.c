/* Link and arcade stubs, track sections and placements, props and object
 * bounce tasks (0x80048310-0x8004C190).
 * One retail object: a pad word follows it. */
/* module: 0x80048310 0x8004C190 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_names.h"
#include "offroad_track.h"
#include "offroad_draw.h"
#include "offroad_os.h"
#include "offroad_scheduler_matching.h"
#include "offroad_scene.h"
#include "offroad_camera.h"
#include "offroad_object.h"
#include "offroad_collision.h"

extern void TaskExit(void);
extern s32 gTrackExtraAssets[], gTrackAssets[];
extern TrackDesc *gTrackDescs[];
extern u32 gTrackObjImageBase, gTrackObjPaletteBase, gTrackObjPaletteTable;
extern u32 gWindowForwardPrev[];
extern u32 gTrackPlacements;
extern s32 gPathWrapLength, gTrackLengthNeg, gTrackHalfLength, gTrackLenNegHalf;
extern u32 gPlayerSectionId[];
extern s32 gPropKnockedBitCount;
extern u32 *gTrackSectionInit;
extern u32 gSectionObjCountBuf[];
extern void ObjPoolInit(void), TrackClearSectionFlags(void);
extern void TrackRefreshWindows(void);
extern void ObjSortActive(s32);
extern void AnimInitPool(void);
extern unsigned char gSectionFlags[256];
extern void TrackLoadSections(void);
extern void ObjFreeTagged(u32, u32);
extern void TrackUnloadSections(void);
extern void PropApplyKnocked(SceneObject *);
extern u32 gLow16Mask, gObjFlagKnockable;
extern u32 gPropFallEndClear;
extern u32 gPropFallStartClear;
extern void ObjBounceRun(s32 mode);
extern float *ObjBoxLowestCorner(SceneObject *);
extern float ObjBoxTopY(void);
extern float gGravity;
extern s32 gItemsHeightUnusedArg; /* only passed as a fifth argument that CollSectionItemsHeight (four parameters) ignores */
extern RacerVec3 gBounceGroundNormal;
extern RacerVec3 gObjLowCorner;
extern float FloatRecipSafe(float);
extern s32 AngleAtan2(float, float);
extern s32 RaceAnyPlayerBetween(s32, s32);
extern float RandSigned(void);
extern u32 gSlideBoostItemFlag, gObjDoubleListMask;
extern s32 gSlideSpawnTemplates[];

/* Empty link-play stubs. LinkStubDropped runs when linked players drop out;
 * the front-end overlay creates TrackStubTask as a task. */
void LinkStubDropped(void) {}
void TrackStubTask(void) {}
void LinkStubTask(void) {}

/* Empty link stub; callers pass a RaceLinkPacket slot state (3 or 7). */
void LinkStubSetState(s32 state) {
}

/* Empty stub. */
void LinkSendStub(void)
{
}

/* Empty stub; the front-end overlay calls it before creating TrackStubTask. */
void TrackStub(void)
{
}

/* Empty link stub: the first step of a mode start when link play is on. */
void LinkStubModeBegin(void) {
}

/* Empty link stub, called when link play is on once a mode's tasks are set up. */
void LinkStubModeReady(void) {
}

/* Empty stub, called once at boot by GameMain. */
void BootStub(void) {
}

/* Empty stub. */
void FrameEndStub(void)
{
}

/* Callback (address built in code) that only calls TaskExit. */
void DemoExitTask(void)
{
    TaskExit();
}

/* Empty stub, called by GameModeStartTask, DemoRaceStartTask and RaceStartTask. */
void RaceStartStub(void) {
}

/* Arcade operator setting by id (ArcadeSettingId); only four are kept, else 0. */
s32 ArcadeValueGet(s32 selector)
{
    u32 result;
    switch (selector) {
    case ARCADE_DIFFICULTY: result = gArcadeDifficulty; break;
    case ARCADE_CONTINUE_CASH: result = gArcadeContinueCash; break;
    case ARCADE_START_BONUS_TIME: result = gArcadeStartBonusTime; break;
    case ARCADE_CHECKPOINT_BONUS_TIME: result = gArcadeCheckpointBonusTime; break;
    default: result = 0; break;
    }
    return result;
}

/* Empty: the cabinet stored a setting or audit value (ArcadeAuditId). */
void ArcadeStubSet(s32 id, s32 value) {
}

/* Empty: the cabinet added 1 to an audit counter (ArcadeAuditId). */
void ArcadeStubCount(s32 event)
{
}

/* Empty: the cabinet read count words of its settings memory at offset into
 * buffer. The front-end overlay checksums nine blocks read with it. */
void ArcadeStubRead(s32 offset, s32 count, s32 *buffer)
{
}

/* Empty: the cabinet wrote count words of data to its settings memory at
 * offset. */
void ArcadeStubWrite(s32 offset, s32 count, s32 *data)
{
}

/* Empty stub. */
void TrackUnused1(void)
{
}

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
        gTrackObjPaletteBase = AssetDescUnpack((SheetDesc *)assets[0], &gTrackObjImageBase);
        assets++;
        pending--;
    }
    remaining = *assets++;
    while (remaining != 0) {
        gTrackObjPaletteBase = AssetDescUnpack((SheetDesc *)assets[0], &gTrackObjImageBase);
        assets++;
        remaining--;
    }
    paletteTable = description->paletteTable;
    sections = description->sections;
    count = gNumPlayers;
    gTrackObjPaletteTable = paletteTable;
    gTrackSections = (TrackSection *)sections; /* section addresses are integer sums here, as in retail */
    for (i = 0; i < count; i++) {
        gWindowForwardPrev[i] = gPathDirection;
        gWindowForward[i] = gPathDirection;
    }
    j = 0;
    base = (u32)gTrackSections;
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
    gObjBehaviorMap = (ObjBehaviorEntry *)behaviorMap; /* a descriptor word */
    gTrackSectionCount = sectionCount;
    gTrackTimeLimit = timeLimit;
    gTrackHalfLength = size >> 1;
    gTrackLenNegHalf = negative >> 1;
    gNumPaths = numPaths;
    gPaths = (TrackPath **)paths; /* a descriptor word */
    gTrackStartSection = startSection;
    gStartLineDist = startLineDist;
    do {
        shared = description->startSection;
        gPlayerSectionId[j] = shared;
        gWindowBackEndId[j] = shared;
        gWindowAheadEndId[j] = shared;
        shared = base + (description->startSection << 4);
        gWindowBackEnd[j] = (TrackSection *)shared;
        gWindowAheadEnd[j] = (TrackSection *)shared;
        gPlayerSection[j] = (TrackSection *)shared;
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

/* Set up the track objects for a race: reset the object pool and section
   flags, build the camera matrix and yaw sine/cosine, spawn the placements,
   refresh the section windows, then activate, link and sort the objects near
   the camera (axis 0). */
void TrackObjectsInit(void)
{
    ObjPoolInit();
    TrackClearSectionFlags();
    MtxEulerTransInv(gCamera->angle, &gCamera->eye.x, (MtxF34 *)gCamera->mtx); /* Camera.mtx has MtxF34 layout */
    gCameraYawSin[0] = AngleSinCos(gCamera->angle[1], gCameraYawCos);
    TrackSpawnPlacements((u32 *)gTrackPlacements); /* gTrackPlacements holds the list address */
    TrackRefreshWindows();
    ObjResolveLinks(ObjActivateInside(0), 0);
    ObjSortActive(0);
}

/* TrackObjectsInit for a restart at section sectionId: also frees the anim
   pool and the 0xA00 task class, takes the section table from the descriptor desc,
   resets both players' windows to sectionId, clears the knocked-prop bits and
   reloads the per-section object counts. */
void TrackObjectsRestart(TrackDesc *desc, s32 sectionId)
{
    s32 i, j;
    u32 sections, sectionAddr;

    AnimInitPool();
    TaskKillClass(0xA00, 0xA00);
    ObjPoolInit();
    TrackClearSectionFlags();
    MtxEulerTransInv(gCamera->angle, &gCamera->eye.x, (MtxF34 *)gCamera->mtx); /* Camera.mtx has MtxF34 layout */
    sections = desc->sections;
    sectionAddr = sections + ((u32)sectionId << 4);
    gTrackSections = (TrackSection *)sections; /* section addresses are integer sums here, as in retail */
    for (i = 0; i < 2; i++) {
        gWindowBackCount[i] = 0;
        gWindowAheadCount[i] = 0;
        gPlayerSectionId[i] = sectionId;
        gWindowBackEndId[i] = sectionId;
        gWindowAheadEndId[i] = sectionId;
        gWindowBackEnd[i] = (TrackSection *)sectionAddr;
        gWindowAheadEnd[i] = (TrackSection *)sectionAddr;
        gPlayerSection[i] = (TrackSection *)sectionAddr;
    }
    for (j = 0; j < gPropKnockedBitCount >> 5; j++)
        gPropKnockedBits[j] = 0;
    for (j = 0; j <= gTrackSectionCount; j++)
        gSectionObjCountBuf[j] = gTrackSectionInit[j];
    TrackSpawnPlacements((u32 *)gTrackPlacements); /* gTrackPlacements holds the list address */
    TrackRefreshWindows();
    ObjResolveLinks(ObjActivateInside(0), 0);
    ObjSortActive(0);
}

/* Clear all 256 section flags. */
void TrackClearSectionFlags(void) {
    int i = 255;
    unsigned char *flag = &gSectionFlags[255];
    for (; i >= 0; i--) *flag-- = 0;
}

/* Mark every player's section window (TrackMarkWindow), then spawn the objects
   of sections that just entered a window (TrackLoadSections). */
void TrackRefreshWindows(void)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++)
        TrackMarkWindow(gPlayerSection[i], i, gWindowForward[i]);
    TrackLoadSections();
}

/* Mark player slot's window around center with section flag 2: up to
   center->forward sections ahead (1 unless mode is 1), stopping at an ahead end
   (sign bit of flags), and center->backward behind (1 when mode is 1), stopping
   at a back end (flags bit 0). Stores the counts, end sections and ids. */
void TrackMarkWindow(TrackSection *center, s32 slot, s32 mode)
{
    s32 i, limit;
    TrackSection *record;
    gPlayerSectionId[slot] = center->id;
    limit = center->forward;
    if (mode != 1) limit = 1;
    record = center;
    for (i = 0; i <= limit; i++, record++) {
        gSectionFlags[record->id] |= 2;
        if ((s32)record->flags < 0) { /* sign bit: ahead end */
            limit = i;
            break;
        }
    }
    gWindowAheadCount[slot] = limit;
    gWindowAheadEnd[slot] = center + limit;
    gWindowAheadEndId[slot] = (center + limit)->id;
    limit = center->backward;
    if (mode == 1) limit = 1;
    record = center;
    for (i = 0; i <= limit; i++, record--) {
        gSectionFlags[record->id] |= 2;
        if (record->flags & 1) {
            limit = i;
            break;
        }
    }
    gWindowBackCount[slot] = limit;
    gWindowBackEnd[slot] = center - limit;
    gWindowBackEndId[slot] = (center - limit)->id;
}

/* Free the objects of every section that is loaded (flag 1) but no longer in a
   window (flag 2), and clear its flags. The section address is formed as
   offset + base in integers: retail adds in that order (&base[i] swaps it). */
void TrackUnloadSections(void)
{
    s32 i;
    for (i = 0; i < 256; i++) {
        u32 flags = gSectionFlags[i];
        if (flags & 1) {
            if (!(flags & 2)) {
                TrackSection *base;
                TrackSection *record;
                base = gTrackSections;
                record = (TrackSection *)(i * sizeof(TrackSection) + (u32)base);
                ObjFreeTagged((record->id << 16) | 0x8000, 0x00ff8000);
                gSectionFlags[i] = 0;
            }
        }
    }
}

/* Spawn the objects of every section that entered a window (flag 2 without
   flag 1), and mark every windowed section loaded (flags = 1). The section
   address is an integer sum, offset first: &gTrackSections[i] puts the base
   first and changes three words. */
void TrackLoadSections(void)
{
    s32 i;
    for (i = 0; i < 256; i++) {
        u32 flags = gSectionFlags[i];
        if (flags & 2) {
            if (!(flags & 1)) {
                TrackSection *section;
                section = (TrackSection *)((unsigned long)(i * 16) + (unsigned long)gTrackSections);
                TrackSpawnSection(section->data, section->id);
            }
            gSectionFlags[i] = 1;
        }
    }
}

/* Step from section index to the section holding (x, z), coordinates
 * truncated (TrackSectionStep), and return that section's id. */
s32 TrackSectionAt(float x, float z, s32 index)
{
    TrackSectionStep(gTrackSections + index, (s32)x, (s32)z);
    return gStepSection->id;
}

/* TrackSectionAt for an object: step from section index to the section holding
   the object's x and z and return that section's id. */
s32 TrackObjSectionAt(SceneObject *object, s32 index)
{
    u32 result;
    TrackSection *base;
    TrackSection *record;
    float x, z;
    s32 ix, iz;
    /* Select one neighboring record, then return its ID, not its address. */
    base = gTrackSections;
    index = (u32)index << 4;
    x = object->pos.x;
    z = object->pos.z;
    record = (TrackSection *)((unsigned long)base + (u32)index);
    ix = (s32)x;
    iz = (s32)z;
    TrackSectionStep(record, ix, iz);
    result = gStepSection->id;
    return result;
}

/* Task loop: each frame, for every player whose gWindowForward entry is
   unchanged, check its gPlayerSection entry against the player's x/z
   (gCameraTargets object, else the gCameras record) with TrackSectionStep and
   reset it to gStepSection when that reports a change. When anything changed
   (including gWindowForward entries), refresh all players through
   TrackMarkWindow, then TrackUnloadSections, wait a frame and TrackLoadSections.
   Each position source makes its own TrackSectionStep call; jump2
   cross-jumps the two calls into one. */
void TrackStreamTask(void)
{
    s32 changed;
    s32 i;

    while (1) {
        changed = 0;
        for (i = 0; i < gNumPlayers; i++) {
            if (gWindowForwardPrev[i] != gWindowForward[i]) {
                changed++;
            } else {
                if (gCameraTargets[i] != 0) {
                    if (TrackSectionStep(gPlayerSection[i], (s32)gCameraTargets[i]->pos.x, (s32)gCameraTargets[i]->pos.z)) {
                        changed++;
                        gPlayerSection[i] = gStepSection;
                    }
                } else if (TrackSectionStep(gPlayerSection[i], (s32)gCameras[i].eye.x, (s32)gCameras[i].eye.z)) {
                    changed++;
                    gPlayerSection[i] = gStepSection;
                }
            }
            gWindowForwardPrev[i] = gWindowForward[i];
        }
        if (changed > 0) {
            for (i = 0; i < gNumPlayers; i++) {
                TrackMarkWindow(gPlayerSection[i], i, gWindowForward[i]);
            }
            TrackUnloadSections();
            TaskWait(0, 1);
            TrackLoadSections();
        }
        TaskWait(0, 1);
    }
}

/* Step each player's section until it holds the player's camera target
   (TrackSectionStep returns 0), then mark every window and unload/load sections. */
void TrackSettleSections(void)
{
    s32 i;
    s32 result;

    for (i = 0; i < gNumPlayers; i++) {
        do {
            result = TrackSectionStep(gPlayerSection[i], gCameraTargets[i]->pos.x, gCameraTargets[i]->pos.z);
            gPlayerSection[i] = gStepSection;
        } while (result);
    }
    for (i = 0; i < gNumPlayers; i++) {
        TrackMarkWindow(gPlayerSection[i], i, gWindowForward[i]);
    }
    TrackUnloadSections();
    TrackLoadSections();
}

/* The section data's edge list is {count, count x {x0, z0, x1, z1}} for the
   forward edges, then the same for the backward edges.  If (x, z) is on the
   inner side of an edge, gStepSection moves to the neighbouring section
   (or the wrap section gTrackSections when the section's flag says so) and the
   direction is returned; otherwise gStepSection = record and 0 is returned.
   The gotos keep retail's block order: the exits sit after the main return
   and share the wrap/found tails (structured guards and if/else exits do
   not match). */
s32 TrackSectionStep(TrackSection *record, s32 x, s32 z)
{
    s32 *cursor;
    TrackSection *selected;
    s32 x0, z0;
    s32 remaining;
    s32 delta;
    float dx, dz;
    float product;
    float zero;
    s32 count;

    cursor = (s32 *)record->data;
    x0 = *cursor++;
    remaining = x0 - 1;
    count = x0;
    x0 = *cursor;
    if (count == 0) goto backward_edges;
    if (remaining < 0) goto backward_edges;
    {
        zero = 0.0f;
        do {
            s32 x1, z1;

            cursor++;
            z0 = *cursor;
            delta = x - x0;
            cursor++;
            x1 = *cursor++;
            z1 = *cursor;
            dx = delta;
            delta = z - z0;
            z0 -= z1;
            dz = z0;
            product = dz * dx;
            x0 = x1 - x0;
            dx = x0;
            dz = delta;
            dz = dx * dz + product;
            cursor++;
            if (zero <= dz) goto forward;
            x0 = *cursor;
        } while (--remaining >= 0);
    }
backward_edges:
    x0--;
    remaining = x0;
    if (x0 >= 0) {
        cursor++;
        x0 = *cursor;
        zero = 0.0f;
        do {
            s32 x1, z1;

            cursor++;
            z0 = *cursor;
            delta = x - x0;
            cursor++;
            x1 = *cursor++;
            z1 = *cursor;
            dx = delta;
            delta = z - z0;
            z0 -= z1;
            dz = z0;
            product = dz * dx;
            x0 = x1 - x0;
            dx = x0;
            dz = delta;
            dz = dx * dz + product;
            cursor++;
            if (zero <= dz) goto backward;
            x0 = *cursor;
        } while (--remaining >= 0);
    }
    gStepSection = record;
    return 0;

backward:
    x0 = -1;
    if (record->flags & 1) goto wrap;
    selected = record - 1;
    goto found;
forward:
    x0 = 1;
    if ((s32)record->flags < 0) goto wrap;
    selected = record + 1;
    goto found;
wrap:
    selected = gTrackSections;
found:
    gStepSection = selected;
    return x0;
}

/* Shared with TrackSpawnPlacements.c / TrackSpawnSection.c (host tests include both). */
#ifndef TRACK_PLACEMENT_TYPES
#define TRACK_PLACEMENT_TYPES
/* Placed objects: unk8 and unk10 hold the packed IDs of the first and second
   linked objects; tag is (index << 24) | (section << 16) | 0x8000, or the
   stream's ID. */
#endif
extern u32 gSpawnAllPlacements, gLow16Mask, gPlacementSkipByKind[], gObjFlagKnockable;

/* Spawn a placement list {count, then item, tag pairs}: create each object
   (unless its kind is skipped), copy tag, progress, kind, the linked IDs from
   item->refs, position and yaw, add it to the dormant list, apply the knocked
   state and start its behaviour. */
void TrackSpawnPlacements(u32 *cursor)
{
    TrackItem *description;
    SceneObject *object;
    u32 flags, mask;
    u32 value;
    s32 remaining;
    u32 first;
    s32 second;
    first = *cursor++;
    if (first != 0) {
        remaining = (s32)(first - 1U);
        description = (TrackItem *)(unsigned long)*cursor++;
        if (remaining >= 0) {
            do {
                if (!gSpawnAllPlacements && gPlacementSkipByKind[description->kind & gLow16Mask]) {
                    cursor++;
                } else {
                    object = TrackObjCreate(description);
                    object->tag = *cursor;
                    object->progress = description->progress;
                    object->kind = description->kind;
                    first = description->refs;
                    mask = gLow16Mask;
                    second = first;
                    first &= mask;
                    cursor++;
                    if (first != 0xffff) {
                        value = object->tag;
                        first <<= 24;
                        second >>= 16;
                        first |= value & 0x00ff8000;
                        first >>= 16;
                        object->slot = first;
                        if (second >= 0) {
                            value = object->tag;
                            second = (s32)((u32)second << 24);
                            first = (u32)second | (value & 0x00ff8000);
                            value = first >> 16;
                            object->prevSlot = value;
                        }
                    }
                    object->pos.x = description->pos.x;
                    object->pos.y = description->pos.y;
                    object->pos.z = description->pos.z;
                    object->angle[0] = 0;
                    value = description->yaw;
                    object->angle[2] = 0;
                    object->angle[1] = value;
                    ObjAddDormant(object);
                    flags = object->flags;
                    if (!(flags & 0x1000) && (flags & gObjFlagKnockable)) {
                        PropApplyKnocked(object);
                        flags = object->flags;
                    }
                    if (flags & gObjFlagHasTask)
                        ObjStartBehavior(object);
                }
                description = (TrackItem *)(unsigned long)*cursor++;
            } while (--remaining >= 0);
        }
    }
}

/* Shared with TrackSpawnPlacements.c / TrackSpawnSection.c (host tests include both). */
#ifndef TRACK_PLACEMENT_TYPES
#define TRACK_PLACEMENT_TYPES
/* Placed objects: unk8 and unk10 hold the packed IDs of the first and second
   linked objects; tag is (index << 24) | (section << 16) | 0x8000, or the
   stream's ID. */
#endif
extern u8 gSectionFlags[];

/* Spawn a section's objects (nine-word items): mark section id loaded (flag 1),
   then create, link and register each item not marked gObjFlagPersistent. */
void TrackSpawnSection(TrackSectionData *description, u32 id)
{
    TrackItem *entry;
    SceneObject *object;
    s32 i;
    u32 tag;
    u32 link;
    s32 back;
    u32 value;
    u32 flags;

    gSectionFlags[id] |= 1;
    entry = description->items;
    i = description->itemCount - 1;
    tag = (id << 16) | 0x8000;
    for (; i >= 0; entry++, i--) {
        if (entry->flags & gObjFlagPersistent) continue;
        object = TrackObjCreate(entry);
        object->tag = tag | (i << 24);
        object->flags &= 0xDCFFFFFF;
        object->progress = entry->progress;
        object->kind = entry->kind;
        link = entry->refs;
        back = link;
        link &= gLow16Mask;
        if (link != 0xFFFF) {
            link <<= 24;
            link |= tag;
            back >>= 16;
            link >>= 16;
            object->slot = link;
            if (back >= 0) {
                back <<= 24;
                back |= tag;
                back = (u32)back >> 16;
                object->prevSlot = back;
            }
        }
        object->pos.x = entry->pos.x;
        object->pos.y = entry->pos.y;
        object->pos.z = entry->pos.z;
        object->angle[0] = 0;
        value = entry->yaw;
        object->angle[2] = 0;
        object->angle[1] = value;
        ObjAddDormant(object);
        flags = object->flags;
        if (!(flags & 0x1000) && (flags & gObjFlagKnockable)) {
            PropApplyKnocked(object);
            flags = object->flags;
        }
        if (flags & gObjFlagHasTask) ObjStartBehavior(object);
    }
}

/* ObjAlloc an object for a track item, give it the track object sheet (palette
   table, palette base, image base) and clear flags 0x23000000. */
SceneObject *TrackObjCreate(TrackItem *description)
{
    SceneObject *object = ObjAlloc((u32 *)description); /* flags and model lead the item, as in a template */
    u32 imageBase, paletteTable, paletteBase, flags;
    paletteTable = gTrackObjPaletteTable;
    flags = object->flags;
    imageBase = gTrackObjImageBase;
    paletteBase = gTrackObjPaletteBase;
    object->paletteTable = paletteTable;
    object->imageBase = imageBase;
    object->paletteBase = paletteBase;
    if (flags & 0x23000000) object->flags = flags & ~0x23000000;
    return object;
}

/* Record a knocked prop: index is its tag (prop number in the high half);
   store angle in gPropKnockedAngle and set the prop's gPropKnockedBits bit. */
void PropMarkKnocked(u32 index, s32 angle)
{
    s32 pad[2]; /* unused; retail reserves an 8-byte frame */
    u32 bit;

    index >>= 16;
    gPropKnockedAngle[index] = angle;
    bit = index & 31;
    index >>= 5;
    gPropKnockedBits[index] |= 1U << bit;
}

/* Put a prop that was already knocked (its gPropKnockedBits bit is set) in
   its fallen pose: tilt pitch and roll by the knocked angle against its yaw,
   or with flag 4 set the yaw and pitch it by -90 degrees; then stop its anim
   and task. */
void PropApplyKnocked(SceneObject *object)
{
    u32 index = OBJ_KIND_HI(object); /* prop index into gPropKnockedBits / gPropKnockedAngle */
    float first, second;
    float scale;
    u32 bit;
    bit = index & 31;
    if (gPropKnockedBits[index >> 5] & (1 << bit)) {
        if (!(object->flags & 4)) {
            second = AngleSinCosLerp(object->angle[1] - gPropKnockedAngle[index], &first);
            scale = 1073741824.0f;
            first *= scale;
            object->angle[0] -= MathAngleFromFloat(&first);
            second *= scale;
            object->angle[2] -= MathAngleFromFloat(&second);
        } else {
            object->angle[1] = gPropKnockedAngle[index];
            object->angle[0] += 0xC0000000U;
        }
        if (object->flags & gObjFlagHasAnim) AnimStop(object);
        object->task = 0;
        object->flags &= ~gPropFallEndClear;
        object->flags &= ~gObjFlagHasTask;
    }
}

/* Thread that swings an object's angle through 90 degrees (9 per tick of
   gFrameTicks), first recording the start angle in gPropKnockedAngle and the bit
   in gPropKnockedBits, then clears the thread. Same shape as PropFallAngledTask; the
   angle-unit factor sits in its own local degToAngle, whose line break gives the
   extra hazard nop after its mtc1. */

void PropFallTask(void)
{
    PropFallCtx *ctx = TASK_CTX(PropFallCtx);
    SceneObject *obj = ctx->obj;
    u32 id;
    s32 bit;
    s32 startPitch;
    float step[1];
    float swept;
    float degToAngle;

    obj->flags &= ~gPropFallStartClear;
    id = OBJ_KIND_HI(obj);
    obj->angle[1] = gPropKnockedAngle[id] = ctx->u18.angle;
    bit = id & 0x1F;
    if (bit > 0) {
        bit = 1 << bit;
    } else {
        bit = 1 >> bit;
    }
    id >>= 5;
    gPropKnockedBits[id] |= bit;
    startPitch = obj->angle[0];
    TASK_CTX(PropFallCtx)->u18.dist = 0;
loop:
    step[0] = gFrameTicks;
    step[0] *= 9.0f;
    degToAngle = 11930465.0f;
    swept = TASK_CTX(PropFallCtx)->u18.dist += step[0];
    step[0] = swept * degToAngle;
    bit = startPitch - MathAngleFromFloat(step);
    obj->angle[0] = bit;
    if (!(swept >= 90.0f)) {
        TaskWait(0, 1);
        goto loop; /* as a C loop, loop optimisation changes the code */
    }
    if (obj->flags & gObjFlagHasAnim) {
        AnimStop(obj);
    }
    obj->task = 0;
    obj->flags &= ~gPropFallEndClear;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}

/* Task: like PropFallTask, records the knock, then tilts pitch and roll by
   cos/sin of the hit angle against the prop's yaw through 90 degrees (9 per
   tick) and exits.
   The address-taken cosine and step are one-element arrays: as arrays their
   stack slots keep their order against the pointer loads, as in retail.
   One int (`bit`) also carries the moved pitch/roll results. */
void PropFallAngledTask(void)
{
    PropFallCtx *ctx = TASK_CTX(PropFallCtx);
    SceneObject *obj = ctx->obj;
    u32 id;
    s32 bit;
    u32 mask;
    u32 clearMask;
    s32 diff;
    s32 angle;
    s32 startPitch, startRoll;
    float cosine[1];
    float sine;
    float step[1];
    float swept;

    clearMask = gPropFallStartClear;
    id = OBJ_KIND_HI(obj);
    clearMask = ~clearMask;
    obj->flags &= clearMask;
    angle = ctx->u18.angle;
    gPropKnockedAngle[id] = angle;
    bit = id & 0x1F;
    diff = obj->angle[1] - angle;
    if (bit > 0) {
        mask = 1 << bit;
    } else {
        mask = 1 >> bit;
    }
    id >>= 5;
    gPropKnockedBits[id] |= mask;
    sine = AngleSinCosLerp(diff, cosine);
    startPitch = obj->angle[0];
    startRoll = obj->angle[2];
    TASK_CTX(PropFallCtx)->u18.dist = 0;
loop:
    step[0] = gFrameTicks;
    step[0] *= 9.0f;
    swept = TASK_CTX(PropFallCtx)->u18.dist += step[0];
    step[0] = cosine[0] * swept * 11930465.0f;
    bit = startPitch - MathAngleFromFloat(step);
    obj->angle[0] = bit;
    step[0] = sine * swept * 11930465.0f;
    bit = startRoll - MathAngleFromFloat(step);
    obj->angle[2] = bit;
    if (!(swept >= 90.0f)) {
        TaskWait(0, 1);
        goto loop; /* as a C loop, loop optimisation changes the code */
    }
    if (obj->flags & gObjFlagHasAnim) {
        AnimStop(obj);
    }
    obj->task = 0;
    obj->flags &= ~gPropFallEndClear;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}

/* Empty stub; nothing calls it. */
void TrackUnused2(void)
{
}

/* Task step that only exits; nothing refers to it. */
void TrackUnusedExitTask(void)
{
    TaskExit();
}

/* Empty stub; nothing calls it. */
void TrackUnused3(void)
{
}

/* Bounce task entry: ObjBounceRun mode 0 (keeps half the speed, then settles). */
void ObjBounce50Task(void)
{
    ObjBounceRun(0);
}

/* Bounce task entry: ObjBounceRun mode 1 (keeps 0.75 of the speed, no settling). */
void ObjBounce75Task(void)
{
    ObjBounceRun(1);
}

/* Thread that drops an object (mode 0: half bounce, else 0.75) onto the
   collision grid: it spins and falls, hands a lost triangle to
   ObjRailBounce, bounces off the ground with a sound, and once it settles
   (mode != 1) slides to rest along gObjGroundNormal. The scratch float f is
   address-taken (sp+0x18) and every assignment to it is stored. As in
   ObjHopTask the ground and bounce fields are read through pointers,
   which keeps those loads after the stores to f; k carries the
   gCollHitCellIndex value and then the lost triangle, t the ground value and the
   landing height, and each `x = ...; x *= scale;` sits on two lines. */

void ObjBounceRun(s32 mode)
{
    ObjBounceCtx *self;
    SceneObject *obj;
    float f;
    float dt;
    float d;
    float scale;
    float x;
    float z;
    float t;
    float *pos;
    float *groundPtr;
    float *bounce;
    s32 hi;
    s32 id;
    s32 n;
    s32 k;
    s32 cell;
    s32 slot;

    scale = 0.75f;
    if (mode == 0) {
        scale = 0.5f;
    }
    self = TASK_CTX(ObjBounceCtx);
    obj = self->obj;
    hi = *(u16 *)&obj->tag;
    obj->task = (SceneTask *)self;
    obj->flags |= 0x20000;
    id = hi & 0xFF;
    self->cell = id;
    hi &= 0xFF00;
    self->tri = 0;
    self->pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->prevDepth = 0;
    self->depthDelta = 0;
    self->bounce.factor = self->vel[1];
fall:
    dt = gFrameTicks;
    f = dt * self->spin[0];
    obj->angle[0] += MathAngleFromFloat(&f);
    f = dt * self->spin[1];
    obj->angle[1] += MathAngleFromFloat(&f);
    f = dt * self->spin[2];
    obj->angle[2] += MathAngleFromFloat(&f);
    obj->pos.x += dt * self->vel[0];
    obj->pos.y += dt * self->vel[1];
    self->vel[1] += dt * -gGravity;
    dt *= self->vel[2];
    obj->pos.z += dt;
    self->pos = pos = ObjBoxLowestCorner(obj);
    gObjLowCorner.x = pos[0];
    gObjLowCorner.y = pos[1];
    gObjLowCorner.z = pos[2];
    gSectionObjCounts[self->cell]--;
    f = CollGroundHeight(obj->pos.x, obj->pos.z, &self->cell, &gObjGroundNormal, &self->tri, &self->surface);
    k = COLL_HIT_CELL_ELEM;
    slot = obj->slot;
    cell = self->cell;
    if (f != 1.1754942e-38f) {
        self->ground = f;
        obj->slot = ObjFindTaggedInList(self->tri, k, cell, slot);
    } else {
        k = (s32)self->tri;
        self->tri = 0;
        self->surface = -1;
        if (k != 0) {
            ObjRailBounce((TrackItem *)k, obj, (SceneTask *)self); /* SceneTask layout up to 0x48 */
            if (((gTrackSections[self->cell].flags >> 1) & 1) & (mode == 0)) {
                if (self->sound > 0) {
                    SoundPlayAtObject(self->sound, obj, self->volume);
                }
            }
        }
    }
    id = self->cell;
    gSectionObjCounts[id]++;
    id |= hi;
    id <<= 16;
    id |= 0x8000;
    obj->tag = id;
    if (self->tri != 0) {
        obj->progress = self->tri->progress;
    }
    if (self->ground == 1.1754942e-38f) {
        self->ground = 1e-05f;
    }
    f = self->ground;
    d = gObjLowCorner.y + obj->pos.y;
    f = f - d;
    if (!(f >= 0.0f)) {
        f = f + obj->pos.y;
        groundPtr = &self->ground;
        t = *groundPtr;
        f = f - t;
        d = f;
        if (gTrackSections[self->cell].flags & 2) {
            d -= self->prevDepth;
            self->prevDepth = f;
            self->depthDelta = d;
            if (!(d < 0.0f)) {
                f = CollSectionItemsHeight(obj->pos.x, obj->pos.z, &self->cell, &gBounceGroundNormal.x, &gItemsHeightUnusedArg);
                if (f != 1.1754942e-38f) {
                    t = ObjBoxTopY() + obj->pos.y;
                    if (!(t < f)) {
                        f = gBounceGroundNormal.y;
                        f = f * self->vel[1];
                        self->vel[1] = f;
                        d = gFrameTicks;
                        f = f * d;
                        f = f + obj->pos.y;
                        obj->pos.y = f;
                        if (self->sound > 0) {
                            SoundPlayAtObject(self->sound, obj, self->volume);
                        }
                    }
                }
            }
        }
next:
        TaskWait(0, 1);
        goto fall;
    }
    f = f + obj->pos.y;
    obj->pos.y = f;
    d = self->vel[1];
    if (d >= 0.0f) {
        goto next;
    }
    if (self->sound > 0) {
        SoundPlayAtObject(self->sound, obj, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    x = self->vel[0];
    x *= scale;
    f = x;
    z = self->vel[2];
    z *= scale;
    f = z;
    bounce = &self->bounce.factor;
    d = *bounce;
    d *= scale;
    *bounce = d;
    self->vel[0] = x;
    self->vel[2] = z;
    self->vel[1] = d;
    d *= 0.5f;
    if (gGravity < d) {
        goto next;
    }
    if (mode != 1) {
        self->bounce.settleTicks = 18;
        self->vel[0] = gObjGroundNormal.x;
        self->vel[1] = gObjGroundNormal.y;
        self->vel[2] = gObjGroundNormal.z;
        n = ObjSettleSpin(obj, (SceneTask *)self); /* SceneTask layout up to 0x48 */
        do {
            TaskWait(0, 1);
            dt = gFrameTicks;
            n -= gFrameTicks;
            if (n < 0) {
                dt += n;
            }
            f = dt * self->spin[0];
            obj->angle[0] += MathAngleFromFloat(&f);
            f = dt * self->spin[1];
            obj->angle[1] += MathAngleFromFloat(&f);
            f = dt * self->spin[2];
            obj->angle[2] += MathAngleFromFloat(&f);
            f = ObjBoxLowestCorner(obj)[1];
            f = f + obj->pos.y;
            groundPtr = &self->ground;
            f = *groundPtr - f;
            f = f + obj->pos.y;
            obj->pos.y = f;
        } while (n > 0);
    }
    obj->task = 0;
    obj->flags &= ~0x20000;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}

/* Transform the eight corners of the object's bounding box by its rotation
   (MtxEuler builds the 3x4 matrix gObjRotMtx) into gObjBoxCorners and
   return the transformed corner with the lowest y.
   Source shape (matched 2026-10-27, pass 44):
   - The corner list gXformVerts (the projected-vertex buffer, borrowed here
     as 24 floats: hence (float *)) is written through two pointers: p for the
     first corner and every even word after it, q (copied from p, then
     stepped before each store) for the odd words. Copying q from p and
     incrementing it separately (p changes in between, so combine cannot
     fold the two) is retail's `move v0,v1; addiu v0,v0,4`; the loop then
     walks the list from q - 22.
   - One set of floats serves the whole function: a/b/c hold the box
     minimum (box->min) and then the loop's partial products, u/v/w hold
     the box maximum (box->max) and then the corner being transformed.
     Retail gives min.x/min.y/min.z the product registers (f8/f6/f4)
     and max the point registers (f10..f14); only shared pseudos
     explain that. p is likewise reused as the matrix walker (retail v1).
   - k = 2 is a variable: retail hoists `li a3,8` out of the loop and uses
     it for `q += 2` and the second matrix skip, while the first skip is an
     immediate (a constant subscript would fold into the offset).
   - Rows 0/1 accumulate in memory: once the temporary holding a stored
     partial product is reassigned, CSE has no register for it and reloads
     *o (retail's reload after the m2*z store); row 0/2 sums accumulate in
     c, which lifts c above b and a in global-alloc (f4/f6/f8). */

float *ObjBoxLowestCorner(SceneObject *obj)
{
    SceneModel *box;
    float *p;
    float *q;
    float *o;
    float *best;
    float lo;
    float a, b, c;
    float u, v, w;
    float t;
    s32 i;
    s32 k;

    MtxEuler(obj->angle, gObjRotMtx);
    box = obj->model;
    a = box->min.x;
    c = box->min.z;
    b = box->min.y;
    p = (float *)gXformVerts;
    *p++ = a;
    v = box->max.x;
    *p++ = b;
    w = box->max.y;
    *p++ = c;
    u = box->max.z;
    q = p;
    *p = v;
    p += 2;
    q++;
    *q = b;
    *p = c;
    p += 2;
    q += 2;
    *q = v;
    *p = b;
    p += 2;
    q += 2;
    *q = u;
    *p = a;
    p += 2;
    q += 2;
    *q = b;
    *p = u;
    p += 2;
    q += 2;
    *q = a;
    *p = w;
    p += 2;
    q += 2;
    *q = c;
    *p = v;
    p += 2;
    q += 2;
    *q = w;
    *p = c;
    p += 2;
    q += 2;
    *q = v;
    *p = w;
    p += 2;
    q += 2;
    *q = u;
    *p = a;
    p += 2;
    q += 2;
    *q = w;
    *p = u;
    best = o = &gObjBoxCorners[0].x;
    lo = gReciprocals[0];
    q -= 22;
    k = 2;
    for (i = 7; i >= 0; i--) {
        p = gObjRotMtx[0];
        u = q[0];
        v = q[1];
        q += k;
        w = *q++;
        a = *p++ * u;
        c = *p++ * v;
        *o = a;
        b = *p * w;
        p += 2;
        c = c + *o;
        a = *p++ * u;
        *o = b;
        b = *p++ * v;
        t = *p * w;
        p += k;
        c = c + *o;
        *o = c;
        o++;
        c = *p++ * u;
        *o = a;
        t = t + b;
        b = *p++ * v;
        t = t + *o;
        a = *p * w;
        *o = t;
        o++;
        if (t < lo) {
            lo = t;
            best = o;
        }
        c = c + b;
        c = c + a;
        *o = c;
        o++;
    }
    return best - 2;
}

/* Highest Y among the eight points, starting from -gReciprocals[0]. */
float ObjBoxTopY(void)
{
    RacerVec3 *point = gObjBoxCorners;
    s32 i = 7;
    float best = -gReciprocals[0];
    do {
        if (best < point->y) {
            best = point->y;
        }
        i--;
        point++;
    } while (i >= 0);
    return best;
}

/* Pitch and roll of the ground normal held in the context's vel (atan2 of z
   and of x against y) minus the object's own pitch and roll, as floats. */
void ObjGroundTiltAngles(SceneObject *object, SceneTask *ctx, float *pitchOut, float *rollOut)
{
    s32 pitchDelta = AngleAtan2Lerp(ctx->vel[2], ctx->vel[1]);
    s32 rollDelta = AngleAtan2Lerp(ctx->vel[0], ctx->vel[1]);
    pitchDelta = (s32)((u32)pitchDelta - (u32)object->angle[0]);
    rollDelta = (s32)((u32)rollDelta - (u32)object->angle[2]);
    *pitchOut = (float)pitchDelta;
    *rollOut = (float)rollDelta;
}

/* Spread the pitch and roll still needed to lie on the ground over settleTicks: set spin X/Z per tick and return settleTicks. */
s32 ObjSettleSpin(SceneObject *object, SceneTask *motion)
{
    float pitch, roll;
    s32 a, b, ticks;
    float f, scale;

    ObjGroundTiltAngles(object, motion, &pitch, &roll);
    pitch *= 0.000000000931322574615478515625f;
    roll *= 0.000000000931322574615478515625f;
    a = MathAngleFromFloat(&pitch);
    b = MathAngleFromFloat(&roll);
    scale = 0.000000000931322574615478515625f;
    f = a;
    pitch -= f;
    f = pitch * scale;
    roll -= b;
    ticks = motion->settleTicks;
    scale *= roll;
    pitch = f;
    roll = scale;
    f = FloatRecipSafe(ticks);
    pitch *= f;
    roll *= f;
    motion->spin[0] = pitch;
    motion->spin[2] = roll;
    return ticks;
}

/* Guard-rail bounce. Matched in pass 56 (2026-12-08).
 * Forms with retail evidence:
 * - The prev path repeats the block header and jumps back to `n--`; jump2
 *   merges the header into the entry one (retail's label at 8004a670).
 * - s is an accumulator: `sn = s;` (retail mov.s f10,f0), then s is updated
 *   in place (f0) into the new vz. Because s changes, CSE keeps the copy.
 * - a is built in place (f2); `a = -s; a *= ...` gives retail's line nops.
 * - k holds q->x and c * vx (f14); t holds q->z and a * c (f6).
 * - dt is read between the first two writes to c, so the dead-looking
 *   `c = vx` store survives as in retail. */

/* Bounce off the guard rail: find the cell holding `it`, then the next two
   flag-0x100 items after it (crossing into following cells), and reflect
   ctx's velocity off the segment between them (0.95 restitution), moving
   obj by one frame of the new velocity. Without a segment the velocity is
   zeroed. */
void ObjRailBounce(TrackItem *it, SceneObject *obj, SceneTask *ctx)
{
    s32 d;
    s32 off;
    TrackSection *cell;
    s32 n;
    s32 cellFlags;
    float c;
    TrackItem *q;
    float s;
    u32 mask;
    float k;
    float t;
    float a;
    float vx;
    float sn;
    float dt;
    float p;

    cell = &gTrackSections[ctx->cell];
    q = (TrackItem *)cell->data;
    n = ((TrackSectionData *)q)->groupCount[0];
    n += ((TrackSectionData *)q)->groupCount[1];
    n += ((TrackSectionData *)q)->groupCount[2];
    q = ((TrackSectionData *)q)->items;
top:
    n--;
    off = (s32)it - (s32)q;
    if (0 > off) {
        goto prev;
    }
    d = n - off;
    n = d + 1;
    mask = 0x100;
    if (d <= 0) {
        goto next1;
    }
    goto dec1;
loop1:
    if (it->flags & mask) {
        goto found1;
    }
    it++;
dec1:
    n--;
    if (n >= 0) {
        goto loop1;
    }
next1:
    cellFlags = cell->flags;
    cell++;
    it = (TrackItem *)cell->data;
    if (cellFlags < 0) {
        goto stop;
    }
    n = ((TrackSectionData *)it)->groupCount[0];
    n += ((TrackSectionData *)it)->groupCount[1];
    n += ((TrackSectionData *)it)->groupCount[2];
    it = ((TrackSectionData *)it)->items;
    goto dec1;
found1:
    n--;
    q = it + 1;
    if (n < 0) {
        goto next2;
    }
test2:
    if (n < 0) {
        goto next2;
    }
loop2:
    n--;
    if (q->flags & mask) {
        goto found2;
    }
    q++;
    if (n >= 0) {
        goto loop2;
    }
next2:
    cellFlags = cell->flags;
    cell++;
    q = (TrackItem *)cell->data;
    if (cellFlags < 0) {
        goto stop;
    }
    n = ((TrackSectionData *)q)->groupCount[0];
    n += ((TrackSectionData *)q)->groupCount[1];
    n += ((TrackSectionData *)q)->groupCount[2];
    n--;
    q = ((TrackSectionData *)q)->items;
    goto test2;
prev:
    if (cell->flags & 1) {
        goto stop;
    }
    cell--;
    q = (TrackItem *)cell->data;
    n = ((TrackSectionData *)q)->groupCount[0];
    n += ((TrackSectionData *)q)->groupCount[1];
    n += ((TrackSectionData *)q)->groupCount[2];
    q = ((TrackSectionData *)q)->items;
    goto top;
stop:
    ctx->vel[0] = 0.0f;
    ctx->vel[2] = 0.0f;
    return;
found2:
    k = q->pos.x;
    t = q->pos.z;
    s = AngleSinCos(AngleAtan2(k - it->pos.x, t - it->pos.z), &c);
    k = c * ctx->vel[0];
    a = -s;
    a *= ctx->vel[2];
    a += k;
    a *= -0.95f;
    sn = s;
    s *= ctx->vel[0];
    s += c * ctx->vel[2];
    p = s * sn;
    s *= c;
    t = a * c;
    vx = t + p;
    s -= a * sn;
    ctx->vel[0] = vx;
    ctx->vel[2] = s;
    c = vx;
    dt = gFrameTicks;
    c = dt * c;
    c = obj->pos.x + c;
    obj->pos.x = c;
    obj->pos.z = s * dt + obj->pos.z;
}

/* Thread for a piece of debris thrown up by a collision: it spins and
   falls onto the collision grid, bounces off the ground with a sound
   (each bounce keeps 0.75 of its speed) and ends once a bounce is too
   weak. Same shape as ObjHopTask/ObjBounceRun: the scratch float f is
   address-taken (sp+0x18), the bounce factor is read through a pointer
   (here the reused p) and d carries the ground sum and the bounce. */

void ObjDebrisTask(void)
{
    ObjBounceCtx *self;
    SceneObject *obj;
    float f;
    float dt;
    float d;
    float x;
    float z;
    float *pos;
    float *p;
    s32 hi;
    s32 id;
    s32 n;

    self = TASK_CTX(ObjBounceCtx);
    obj = self->obj;
    id = *(u16 *)&obj->tag;
    obj->task = (SceneTask *)self;
    obj->flags |= 0x20000;
    hi = id;
    id &= 0xFF;
    self->cell = id;
    hi &= 0xFF00;
    self->tri = 0;
    self->pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->prevDepth = 0;
    self->depthDelta = 0;
    f = -self->vel[1] * 0.2f;
    self->bounce.factor = f;
fall:
    dt = gFrameTicks;
    f = dt * self->spin[0];
    obj->angle[0] += MathAngleFromFloat(&f);
    f = dt * self->spin[1];
    obj->angle[1] += MathAngleFromFloat(&f);
    f = dt * self->spin[2];
    obj->angle[2] += MathAngleFromFloat(&f);
    obj->pos.x += dt * self->vel[0];
    f = dt * self->vel[1];
    obj->pos.y += f;
    f = dt * -gGravity;
    self->vel[1] += f;
    dt *= self->vel[2];
    obj->pos.z += dt;
    self->pos = pos = ObjBoxLowestCorner(obj);
    gObjLowCorner.x = pos[0];
    gObjLowCorner.y = pos[1];
    gObjLowCorner.z = pos[2];
    gSectionObjCounts[self->cell]--;
    f = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &self->cell, &gObjGroundNormal, &self->tri, &self->surface);
    if (f != 1.1754942e-38f) {
        self->ground = f;
        obj->slot = ObjFindTaggedInList(self->tri, COLL_HIT_CELL_ELEM, self->cell, obj->slot);
    } else {
        self->tri = 0;
        self->surface = -1;
    }
    id = self->cell;
    gSectionObjCounts[id]++;
    id |= hi;
    id <<= 16;
    id |= 0x8000;
    obj->tag = id;
    n = (s32)self->tri;
    if (n < 0) {
        obj->progress = ((TrackItem *)n)->progress;
    }
    if (self->ground == 1.1754942e-38f) {
        self->ground = 1e-05f;
    }
    f = self->ground;
    d = gObjLowCorner.y + obj->pos.y;
    f = f - d;
    if (!(f >= 0.0f)) {
next:
        TaskWait(0, 1);
        goto fall;
    }
    f = f + obj->pos.y;
    obj->pos.y = f;
    if (self->vel[1] >= 0.0f) {
        goto next;
    }
    if (self->sound > 0) {
        SoundPlayAtObject(self->sound, obj, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    x = self->vel[0] * 0.75f;
    f = x;
    z = self->vel[2] * 0.75f;
    f = z;
    p = &self->bounce.factor;
    d = *p * 0.75f;
    *p = d;
    self->vel[1] = d;
    d += d;
    self->vel[0] = x;
    self->vel[2] = z;
    if (gGravity < d) {
        goto next;
    }
    obj->task = 0;
    obj->flags &= ~0x20000;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}

/* Thread for a tumbling object: it spins and falls (1.5x gravity) onto the
   collision grid, bounces with a sound (0.7 of its speed, spin reversed
   when it lands steeply tilted) and, once a bounce is weak, rocks itself
   flat on the ground over seven settle rounds. */
/* Object-thread template plus a tilt test (a three-term dot product of
 * gObjGroundNormal with column 1 of gObjRotMtx) and a settle loop.
 * Forms with retail evidence:
 * - Term 1 is `*q * *p++` (retail ties the product to the q value); term 3
 *   goes into k2, and the settle block reuses k2 for the z conversion, so k2
 *   inherits dt's f2 preference and z2/x2 take f2/f8 as in retail.
 * - Term 3 is written `*q` / `* *p++` over two lines: under -g the line
 *   note keeps sched1 from moving the p load ahead, giving retail's
 *   matrix-value-first load order.
 * - `q` is reused for `&x` in the settle block (same-type reuse, like k2).
 *   Without the extra references q stays block-local and local-alloc ranks
 *   it above p, swapping the two pointers (v0/v1); retail's p in v0 needs q
 *   to be a global pseudo. Found by a clean-weight permuter run (pass 52).
 * Semtested in passes 43-45 (dot block + settle, 5,000 seeds identical). */

void ObjTumbleTask(void)
{
    ObjTumbleCtx *self;
    SceneObject *obj;
    float f;
    float x;
    float z;
    float dt;
    float d;
    float *pos;
    float *groundPtr;
    float *bounce;
    float *p;
    float *q;
    float k2;
    s32 hi;
    s32 id;
    s32 n;
    s32 k;
    float w;
    float accel;

    self = TASK_CTX(ObjTumbleCtx);
    obj = self->obj;
    id = *(u16 *)&obj->tag;
    obj->task = (SceneTask *)self;
    obj->flags |= 0x20000;
    hi = id;
    id &= 0xFF;
    self->cell = id;
    hi &= 0xFF00;
    self->tri = 0;
    self->u48.pos = 0;
    self->surface = -1;
    self->ground = 1.1754942e-38f;
    self->u54.count = 0;
    f = self->vel[1];
    self->bounce = f;
    if (self->spin[0] > 59652324.0f) {
        self->spin[0] = 59652324.0f;
    }
fall:
    dt = gFrameTicks;
    f = dt * self->spin[0];
    obj->angle[0] += MathAngleFromFloat(&f);
    f = dt * self->spin[1];
    obj->angle[1] += MathAngleFromFloat(&f);
    f = dt * self->spin[2];
    obj->angle[2] += MathAngleFromFloat(&f);
    w = dt * self->vel[0];
    obj->pos.x += w;
    f = dt * self->vel[1];
    obj->pos.y += f;
    accel = -gGravity;
    accel *= 1.5f;
    f = dt * accel;
    self->vel[1] += f;
    dt *= self->vel[2];
    obj->pos.z += dt;
    self->u48.pos = pos = ObjBoxLowestCorner(obj);
    gObjLowCorner.x = pos[0];
    gObjLowCorner.y = pos[1];
    gObjLowCorner.z = pos[2];
    gSectionObjCounts[self->cell]--;
    f = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &self->cell, &gObjGroundNormal, &self->tri, &self->surface);
    if (f != 1.1754942e-38f) {
        self->ground = f;
        obj->slot = ObjFindTaggedInList(self->tri, COLL_HIT_CELL_ELEM, self->cell, obj->slot);
    } else {
        self->tri = 0;
        self->surface = -1;
    }
    id = self->cell;
    gSectionObjCounts[id]++;
    id |= hi;
    id <<= 16;
    id |= 0x8000;
    obj->tag = id;
    n = (s32)self->tri;
    if (n < 0) {
        obj->progress = ((TrackItem *)n)->progress;
    }
    if (self->ground == 1.1754942e-38f) {
        self->ground = 1e-05f;
    }
    f = self->ground;
    d = gObjLowCorner.y + obj->pos.y;
    w = f - d;
    f = w;
    if (!(w >= 0.0f)) {
        f = self->u54.tilt;
        if (f != 0.0f) {
            ObjSpinBoost((SceneTask *)self, (float)gFrameTicks); /* SceneTask layout up to 0x48 */
        }
next:
        TaskWait(0, 1);
        goto fall;
    }
    f = w + obj->pos.y;
    obj->pos.y = f;
    if (self->sound > 0) {
        SoundPlayAtObject(self->sound, obj, self->volume);
    }
    self->volume -= 16;
    if (self->volume < 32) {
        self->volume = 32;
    }
    f = self->vel[0] * 0.7f;
    self->vel[0] = f;
    f = self->vel[2] * 0.7f;
    self->vel[2] = f;
    p = &gObjGroundNormal.x;
    q = &gObjRotMtx[0][1];
    f = *q * *p++;
    q += 4;
    d = *q * *p++;
    q += 4;
    k2 = *q
        * *p++;
    dt = f + d + k2;
    f = dt;
    d = dt;
    if (d < 0.0f) {
        d = -d;
    }
    if (!(d < 0.7071f)) {
        self->u54.tilt = dt;
        f = self->spin[0] * -0.1f;
        self->spin[0] = f;
        f = self->spin[2] * -0.1f;
        self->spin[2] = f;
    }
    if (self->vel[1] >= 0.0f) {
        goto next;
    }
    f = self->spin[1] * 0.7f;
    bounce = &self->bounce;
    d = *bounce * 0.7f;
    *bounce = d;
    self->vel[1] = d;
    d *= 0.1f;
    self->spin[1] = f;
    if (gGravity < d) {
        goto next;
    }
    self->surface = 7;
    self->vel[0] = gObjGroundNormal.x;
    self->vel[1] = gObjGroundNormal.y;
    self->vel[2] = gObjGroundNormal.z;
settle:
    n = self->surface;
    n--;
    self->surface = n;
    if (n >= 0) {
        if (n > 0) {
            n = 11;
        } else {
            n = 10;
        }
        self->u54.count = n;
        ObjGroundTiltAngles(obj, (SceneTask *)self, &x, &z); /* SceneTask layout up to 0x48 */
        x *= 4.656613e-10f;
        z *= 4.656613e-10f;
        q = &x;
        n = MathAngleFromFloat(q);
        k2 = MathAngleFromFloat(&z);
        f = n;
        x -= f;
        f = 0.0f;
        if (x > 0.5f) {
            f = 1.0f;
        }
        if (x < -0.5f) {
            f = -1.0f;
        }
        x -= f;
        z -= k2;
        f = 0.0f;
        if (z > 0.5f) {
            f = 1.0f;
        }
        if (z < -0.5f) {
            f = -1.0f;
        }
        z -= f;
        x *= 2147483648.0f;
        z *= 2147483648.0f;
        x *= 0.0182f;
        self->spin[0] = x;
        self->u48.dspinx = x;
        z *= 0.0182f;
        self->spin[2] = z;
        self->dspinz = z;
spin:
        TaskWait(0, 1);
        f = self->spin[1] * 0.9f;
        z = gFrameTicks;
        self->spin[1] = f;
        obj->angle[0] += MathAngleFromFloat(&self->spin[0]);
        z = z * self->spin[1];
        obj->angle[1] += MathAngleFromFloat(&z);
        obj->angle[2] += MathAngleFromFloat(&self->spin[2]);
        f = self->spin[0];
        f = f + self->u48.dspinx;
        self->spin[0] = f;
        f = self->spin[2];
        f = f + self->dspinz;
        self->spin[2] = f;
        f = ObjBoxLowestCorner(obj)[1];
        f = f + obj->pos.y;
        groundPtr = &self->ground;
        f = *groundPtr - f;
        f = f + obj->pos.y;
        obj->pos.y = f;
        n = self->u54.count;
        n--;
        if (n > 0) {
            self->u54.count = n;
            goto spin;
        }
        goto settle;
    }
    obj->task = 0;
    obj->flags &= ~0x20000;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}

/* Grow a task context's x and z spin rates (+0x24, +0x2C) by factor / 10. */
void ObjSpinBoost(SceneTask *ctx, float factor)
{
    float scale = factor * 0.1f;

    ctx->spin[0] = scale * ctx->spin[0] + ctx->spin[0];
    ctx->spin[2] = scale * ctx->spin[2] + ctx->spin[2];
}

/* Task for a falling object: it moves with its velocity under a third of
   gravity, keeps its section, tag and ground up to date, fades out when its
   alpha word asks for it, and frees itself once inactive (in two-player games
   only after two inactive frames). */
void ObjDropTask(void)
{
    ObjBounceCtx *ctx = TASK_CTX(ObjBounceCtx);
    SceneObject *obj = ctx->obj;
    u32 hi;
    u32 v;
    float dt;
    float h;

    v = OBJ_TAG_HI(obj);
    obj->task = (SceneTask *)ctx;
    obj->flags |= 0x20000;
    hi = v;
    v &= 0xFF;
    hi &= 0xFF00;
    ctx->cell = v;
    ctx->tri = 0;
    ctx->pos = 0;
    ctx->ground = 1.1754942e-38f;
    ctx->surface = -1;
    h = ctx->vel[1];
    ctx->bounce.factor = h;
    goto step; /* goto-entered loop: retail block order */
loop:
    TaskWait(0, 1);
    v = obj->alpha;
    if ((v & 0x60000000) == 0x60000000) {
        u32 n = (s32)(v & 0xFF00) >> 8;

        if (n < (v & 0xFF)) {
            n = v - n;
            obj->alpha = (v & ~0xFF) | (n & 0xFF);
        }
    }
    if (!(obj->flags & gObjFlagActive)) {
        if (gNumPlayers == 1) {
            obj->task = 0;
            obj->flags &= ~gObjFlagHasTask;
            ObjFree(obj);
            TaskExit();
        } else {
            if (ctx->hidden == 1) {
                obj->task = 0;
                obj->flags &= ~gObjFlagHasTask;
                ObjFree(obj);
                TaskExit();
            }
            ctx->hidden = 1;
        }
    } else {
        ctx->hidden = 0;
    }
step:
    dt = gFrameTicks;
    obj->pos.x += dt * ctx->vel[0];
    h = dt * ctx->vel[1];
    obj->pos.y += h;
    h = -gGravity;
    h *= dt;
    h *= 0.33f;
    obj->pos.y += h;
    obj->pos.z += dt * ctx->vel[2];
    gSectionObjCounts[ctx->cell]--;
    h = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &ctx->cell, &gObjGroundNormal, &ctx->tri, &ctx->surface);
    if (h != 1.1754942e-38f) {
        ctx->ground = h;
        obj->slot = ObjFindTaggedInList(ctx->tri, COLL_HIT_CELL_ELEM, ctx->cell, obj->slot);
    } else {
        ctx->tri = 0;
        ctx->surface = -1;
    }
    v = ctx->cell;
    gSectionObjCounts[v]++;
    v |= hi;
    v <<= 16;
    v |= 0x8000;
    obj->tag = v;
    goto loop;
}

/* Thread that throws an object with a random speed and spin, lets it fall
   onto the collision grid and respawns it at its home triangle. The scratch
   float f is address-taken (sp+0x18); spin[0] is stored before f is set from
   it, n carries the tri test and the walk counter, gCollHitCellIndex is read in
   a record view (COLL_HIT_CELL_ELEM) and the bounce factor through a pointer, which keeps the
   retail order of those loads against the stores before them. */

void ObjHopTask(void)
{
    ObjHopCtx *self;
    SceneObject *obj;
    float f;
    float speed;
    float dt;
    float *pos;
    s32 *p;
    s32 hi;
    s32 id;
    s32 n;
    s32 itemCount;
    float *bounce;

    self = TASK_CTX(ObjHopCtx);
    obj = self->obj;
    obj->task = (SceneTask *)self;
    f = (RandSigned() * 0.5f + 1.0f) * 24.9f;
    speed = f;
    f = AngleCos(obj->angle[1]) * speed;
    self->vel[0] = f;
    f = AngleSin(-obj->angle[1]) * speed;
    self->vel[2] = f;
    f = (RandSigned() * 0.5f + 1.0f) * 8.0f;
    self->spin[1] = 0.0f;
    speed = 6.0f;
    self->spin[2] = 71582792.0f;
    f = f * gGravity;
    self->vel[1] = f;
    f = 71582792.0f;
    self->spin[0] = RandSigned() * speed;
    id = *(u16 *)&obj->tag;
    f = self->spin[0];
    obj->flags |= 0x20000;
    f = self->vel[1];
    hi = id;
    id &= 0xFF;
    self->home = self->cell = id;
    hi &= 0xFF00;
    self->bounce = f;
reset:
        self->tri = 0;
        self->pos = 0;
        self->surface = -1;
        self->ground = 1.1754942e-38f;
wait:
        n = 0x8980;
        if (!RaceAnyPlayerBetween(obj->progress - n, obj->progress + 0x1130)) {
            TaskWait(0, 1);
            goto wait; /* a C loop does not match */
        }
fall:
            dt = gFrameTicks;
            f = dt * self->spin[0];
            obj->angle[0] += MathAngleFromFloat(&f);
            f = dt * self->spin[1];
            obj->angle[1] += MathAngleFromFloat(&f);
            f = dt * self->spin[2];
            obj->angle[2] += MathAngleFromFloat(&f);
            obj->pos.x += dt * self->vel[0];
            f = dt * self->vel[1];
            obj->pos.y += f;
            f = -gGravity;
            f = dt * (f * 0.8f);
            self->vel[1] += f;
            obj->pos.z += dt * self->vel[2];
            self->pos = pos = ObjBoxLowestCorner(obj);
            gObjLowCorner.x = pos[0];
            gObjLowCorner.y = pos[1];
            gObjLowCorner.z = pos[2];
            gSectionObjCounts[self->cell]--;
            f = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &self->cell, &gObjGroundNormal, &self->tri, &self->surface);
            if (f != 1.1754942e-38f) {
                self->ground = f;
                obj->slot = ObjFindTaggedInList(self->tri, COLL_HIT_CELL_ELEM, self->cell, obj->slot);
            } else {
                self->tri = 0;
                self->surface = -1;
            }
            id = self->cell;
            gSectionObjCounts[id]++;
            id |= hi;
            id <<= 16;
            id |= 0x8000;
            obj->tag = id;
            n = (s32)self->tri;
            if (n < 0) {
                obj->progress = ((TrackItem *)n)->progress;
            }
            if (self->ground == 1.1754942e-38f) {
                self->ground = 1e-05f;
            }
            f = self->ground;
            f = f - (gObjLowCorner.y + obj->pos.y);
            if (f >= 0.0f) {
                f = f + obj->pos.y;
                obj->pos.y = f;
                if (!(self->vel[1] >= 0.0f)) {
                    bounce = &self->bounce;
                    f = RandSigned() * 0.5f + 1.0f;
                    f = f * *bounce;
                    self->vel[1] = f;
                    if (self->tri == 0) {
                        goto land;
                    }
                }
            }
            TaskWait(0, 1);
            goto fall;
land:
        gSectionObjCounts[self->cell]--;
        self->cell = self->home;
        gSectionObjCounts[self->cell]++;
        id = self->cell;
        id |= hi;
        id <<= 16;
        id |= 0x8000;
        obj->tag = id;
        p = (s32 *)gTrackSections[self->cell].data;
        n = *p++;
        p += n * 4;
        n = *p++;
        p += n * 4;
        p += 6;
        itemCount = *p++;
        n = (u32)id >> 24;
        n = itemCount - n;
        n--;
        n *= 36;
        p = (s32 *)((u8 *)p + n);
        obj->pos.x = ((TrackItem *)p)->pos.x;
        obj->pos.y = ((TrackItem *)p)->pos.y;
        obj->pos.z = ((TrackItem *)p)->pos.z;
        TaskWait(0, 1);
        goto reset;
}

/* Thread that slides an object along its heading until it leaves the grid,
   spawning trail objects on flagged triangles. Retail's variable reuse: v
   carries the ground pointer, the spawn slot and the saved node; h the
   height and the 4x vel[0] product; node holds obj->progress for both
   RaceAnyPlayerBetween range tests, which keeps it in a1 as in retail. The
   spawned test reads the object spawned on an earlier frame (s3), as
   retail does, and tests gObjDoubleListMask against its word 0 (the list
   link `next`, not the flags at 0x14 that ObjLink tests). */

void ObjSlideTask(void)
{
    ObjSlideTrailCtx *ctx = TASK_CTX(ObjSlideTrailCtx);
    SceneObject *obj = ctx->obj;
    TrackItem *ground;
    SceneObject *spawned;
    u32 cell;
    u32 hi;
    s32 v;
    s32 templateId;
    s32 node;
    float dt;
    float h;

    obj->task = (SceneTask *)ctx;
    h = AngleSinCos(obj->angle[1], &ctx->vel[0]) * 26.0f;
    ctx->vel[2] = h;
    ctx->misses = 0;
    h = ctx->vel[0];
    h *= -26.0f;
    ctx->vel[0] = h;
    cell = OBJ_TAG_HI(obj);
    ctx->tri = 0;
    ctx->pos = 0;
    ctx->ground = 1.1754942e-38f;
    ctx->surface = -1;
    ctx->spawn = -1;
    hi = cell;
    cell &= 0xFF;
    hi &= 0xFF00;
    ctx->cell = cell;
    h = ctx->vel[1];
    ctx->bounce = h;
wait:
    TaskWait(0, 1);
    v = 0x8980;
    node = obj->progress;
    if (RaceAnyPlayerBetween(node - v, node + 0x1130) == 0) {
        goto wait; /* a do-while loop does not match */
    }
loop:
    {
        dt = gFrameTicks;
        obj->pos.x += dt * ctx->vel[0];
        obj->pos.z += dt * ctx->vel[2];
        h = CollGroundHeightSkip(obj->pos.x, obj->pos.z, &ctx->cell, &gObjGroundNormal, &ctx->tri, &ctx->surface);
        if (h != 1.1754942e-38f) {
            ctx->ground = h;
            obj->slot = ObjFindTaggedInList(ctx->tri, COLL_HIT_CELL_ELEM, ctx->cell, obj->slot);
        } else {
            ctx->tri = 0;
            ctx->surface = -1;
            if (++ctx->misses >= 11) {
                goto done;
            }
        }
        cell = ctx->cell;
        cell |= hi;
        cell <<= 16;
        cell |= 0x8000;
        obj->tag = cell;
        v = (s32)ctx->tri;
        if (v < 0) {
            ground = (TrackItem *)v;
            obj->progress = ground->progress;
            node = obj->progress;
            v = ctx->spawn;
            if (v < 0) {
                if ((ground->flags & gSlideBoostItemFlag) && RaceAnyPlayerBetween(node - 0x1900, node) != 0) {
                    h = ctx->vel[0] * 4.0f;
                    ctx->vel[0] = h;
                    ctx->vel[2] *= 4.0f;
                    v = obj->progress;
                    obj->progress = v - 0x1900;
                    SoundPlayAtObject(0xC9, obj, 0xFF);
                    obj->progress = v;
                }
            } else if ((u32)spawned->next & gObjDoubleListMask) {
                /* Retail tests spawned before assigning it (s3 holds the
                   object spawned on an earlier frame). */
                templateId = gSlideSpawnTemplates[v];
                v++;
                v &= 3;
                ctx->spawn = v;
                spawned = ObjAlloc((u32 *)templateId); /* templateId holds the template address */
                spawned->slot = obj->slot;
                spawned->tag = obj->tag;
                spawned->progress = obj->progress;
                spawned->pos.x = obj->pos.x;
                spawned->pos.y = obj->pos.y;
                spawned->pos.z = obj->pos.z;
                spawned->angle[0] = 0;
                spawned->angle[1] = 0;
                spawned->angle[2] = 0;
                ObjAdd(spawned);
            }
        }
        h = ctx->ground;
        obj->pos.y = h;
        TaskWait(0, 1);
        goto loop;
    }
done:
    obj->task = 0;
    obj->flags &= ~gObjFlagHasTask;
    ObjFree(obj);
    TaskExit();
}

/* Callback (address built in code) that only calls TaskExit. */
void ObjBehaviorExitTask38(void)
{
    TaskExit();
}

/* Callback (address built in code) that only calls TaskExit. */
void ObjBehaviorExitTask23(void)
{
    TaskExit();
}

/* Callback (address built in code) that only calls TaskExit. */
void ObjBehaviorExitTask49(void)
{
    TaskExit();
}

/* Callback that only calls TaskExit (cf. ObjBehaviorExitTask38..ObjBehaviorExitTask49). */
void ObjBehaviorExitTask48(void)
{
    TaskExit();
}

/* Move three floats 0.1 toward zero (values within 0.1 are left alone). */
void Vec3StepToZero(float *vec)
{
    u32 i;

    for (i = 0; i < 3; i++) {
        if (vec[i] > 0.1f) {
            vec[i] -= 0.1f;
        } else if (vec[i] < -0.1f) {
            vec[i] += 0.1f;
        }
    }
}
