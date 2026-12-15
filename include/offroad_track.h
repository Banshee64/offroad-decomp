#ifndef OFFROAD_TRACK_H
#define OFFROAD_TRACK_H

#include "offroad_scene.h"

/*
 * Track records: the racing paths (Racer.path, gPaths, gCurPath), the
 * 16-byte section records (gTrackSections) with their item blocks,
 * the AI pace tables and the point lists that path-following objects walk.
 */

/* An (x, z) pair: the outer edge points of a path. */
typedef struct TrackXZ {
    float x, z;
} TrackXZ;

/* One racing path (gPaths[i], Racer.path, gCurPath). Its points come in
 * left/right edge pairs; the centreline is their midpoint. A path links to
 * up to three paths before and after it (branches): PathStepPoint picks
 * one ten points before the end. PathSelectCurrent copies left/right into
 * gPathEdgeA/B (swapped when gPathDirection != 1). */
struct RacerPath {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count; /* points in this path */
    /* 0x08 */ RacerVec3 *left; /* road edge points (laneTarget 0) */
    /* 0x0C */ RacerVec3 *right; /* (laneTarget 1) */
    /* 0x10 */ s32 prevCount; /* paths in prev[] (branches when driving backwards) */
    /* 0x14 */ struct RacerPath *prev[3];
    /* 0x20 */ s32 nextCount;
    /* 0x24 */ struct RacerPath *next[3];
    /* 0x30 */ s32 outerCount; /* (medium) no C reader; equals count in every track's paths */
    /* 0x34 */ TrackXZ *outerLeft; /* outer edges: TrackEdgeTest collides with them, */
    /* 0x38 */ TrackXZ *outerRight; /* pickups spawn between them and the road edge */
    /* 0x3C */ s32 *dist; /* distance of each point from baseDist (progress units) */
    /* 0x40 */ s32 baseDist; /* pathDist = dist[point] + baseDist */
    /* 0x44 */ s32 *heading; /* per-point angle (2^32 per turn); AiSteer averages
                              * its change over the look-ahead into turnAhead */
};
typedef struct RacerPath TrackPath; /* at least 0x48 bytes */

/* One 0x24-byte item of a section's data block: an object to place, a
 * ground triangle, a prop or a guard-rail point. The collision samplers
 * test the model's radius against the distance from pos first, then
 * dispatch on the flags; TrackSpawnPlacements creates an object from it
 * (the rise/slide objects also walk the list as a point path). */
typedef struct TrackItem {
    /* 0x00 */ u32 flags; /* 1: axis-aligned (no rotation by yaw); 8: mesh
                           * (CollShapeHeightMesh); 0x100: guard-rail point
                           * (ObjRailBounce); 0x04000000: skipped by
                           * CollGroundHeightSkip, and the model pointer is
                           * read from word 2 of the record at 0x04 */
    /* 0x04 */ SceneModel *model;
    /* 0x08 */ s32 progress; /* track distance; an object placed on or
                              * landing on the item takes it */
    /* 0x0C */ s32 kind; /* copied to SceneObject.kind. Low half: object
                          * kind (gPlacementSkipByKind) or the ground
                          * surface id (RacerWheel.surface); top half:
                          * terrain flags, or the prop index
                          * (gPropKnockedBits) for props */
    /* 0x10 */ s32 refs; /* low half: linked object index (0xFFFF none);
                          * high half: second, if >= 0 */
    /* 0x14 */ RacerVec3 pos;
    /* 0x20 */ s32 yaw; /* rotation about y (AngleSinCosLerp in the samplers) */
} TrackItem; /* 0x24 bytes */

/* A section's data block (TrackSection.data). TrackSectionStep reads the
 * head as {count, count x {x0, z0, x1, z1}} for the edges into the next
 * section, then the same for the previous one; every other reader
 * (ObjHopTask aside) assumes one edge each way. The items come in six
 * counted groups, then the rest up to itemCount; gCollSectionProps points
 * at groupCount, and CollGroundHeightSkip tests groups 0-2 and the items
 * after group 5. */
typedef struct TrackSectionData {
    /* 0x00 */ s32 nextEdgeCount;
    /* 0x04 */ s32 nextEdge[4];
    /* 0x14 */ s32 prevEdgeCount;
    /* 0x18 */ s32 prevEdge[4];
    /* 0x28 */ s32 groupCount[6]; /* items per group: [1] ground triangles
                                   * (WheelFindGround), [3] solid props
                                   * (RacerCollideProps), [4] loose props
                                   * (RacerCollideLooseProps) */
    /* 0x40 */ s32 itemCount; /* hit index = itemCount - 1 - item number */
    /* 0x44 */ TrackItem items[1];
} TrackSectionData;

/* One 16-byte track section (gTrackSections); the racers' and wheels'
 * section values index this table. */
typedef struct TrackSection {
    /* 0x00 */ u32 flags; /* bit 0: the backward step wraps and the back end
                           * of a window, sign bit: the forward step wraps
                           * and the ahead end (TrackSectionStep,
                           * TrackMarkWindow); 2: ORed into
                           * gCameraTerrainFlags, ceiling test
                           * (RacerCollideCeiling), sound 915
                           * (RacerSurfaceSoundTask), edge scrape speed cap
                           * (RacerCollideEdge); 8: RacerVelTowardPath */
    /* 0x04 */ s32 id; /* TrackSectionAt returns it; index into gSectionFlags */
    /* 0x08 */ s16 backward; /* sections to mark behind (TrackMarkWindow) */
    /* 0x0A */ u16 forward; /* sections to mark ahead */
    /* 0x0C */ TrackSectionData *data;
} TrackSection; /* 0x10 bytes */

/* An AI pace entry (gAiDifficultyPace, gAiTrackPace, gAiStagePace):
 * count is an AI place threshold (AiStartControl and AiPaceMode compare
 * the racer's place with it); bias is added to torqueScale / the pace target. */
typedef struct TrackAiPace {
    /* 0x00 */ s32 count;
    /* 0x04 */ float bias;
} TrackAiPace;

/* One row of gAiPaceTable, by AI place (8 rows). AiPaceMode picks a
 * target column by the aiState flags 0x10000000/0x20000000; the start of
 * a race seeds Racer.speedBonus and torqueScale from the other two, each
 * plus gAiDifficultyPace[gAiDifficulty].bias. */
typedef struct TrackAiPaceRow {
    /* 0x00 */ float target[2]; /* fraction of the leader's progress to keep */
    /* 0x08 */ float speedBonus;
    /* 0x0C */ float torqueScale; /* doubled by AiStartControl when gRacers[0].flags has 0x400001 */
} TrackAiPaceRow; /* 0x10 bytes */

/* A point of an object path (16 bytes). Both path lists in the asset
 * data, gFlyPathPoints (ObjFlyPathStartTask/ObjFlyPathStep) and
 * gTwoPointPathNodes (ObjFollowPathTwoPointTask), are a count word
 * followed by these points. */
typedef struct TrackObjPoint {
    /* 0x00 */ float x, y, z;
    /* 0x0C */ float dist; /* cumulative distance along the path */
} TrackObjPoint; /* 0x10 bytes */

/* A keyframe of an object's path (ObjPathLeaderStep): position and
 * rotation in degrees. */
typedef struct TrackObjKey {
    /* 0x00 */ RacerVec3 pos;
    /* 0x0C */ RacerVec3 rot;
} TrackObjKey; /* 0x18 bytes */

/* A track's descriptor (gTrackDescs[track]); TrackLoad copies it into the
 * track globals; TrackObjectsRestart takes the section table from it. */
typedef struct TrackDesc {
    /* 0x00 */ u32 unk00;
    /* 0x04 */ u32 *sheets; /* two counted lists of texture sheet descriptors */
    /* 0x08 */ u32 paletteTable; /* -> gTrackObjPaletteTable */
    /* 0x0C */ u32 sections; /* -> gTrackSections (16-byte records) */
    /* 0x10 */ u32 placements;
    /* 0x14 */ u32 behaviorMap;
    /* 0x18 */ u32 sectionCount;
    /* 0x1C */ u32 timeLimit;
    /* 0x20 */ s32 length; /* -> gPathWrapLength; half and negated copies */
    /* 0x24 */ u32 numPaths;
    /* 0x28 */ u32 paths;
    /* 0x2C */ u32 startSection;
    /* 0x30 */ u32 startLineDist;
    /* 0x34 */ u32 startCamPos[2];
    /* 0x3C */ u32 finishSection;
    /* 0x40 */ u32 finishLinePos;
    /* 0x44 */ s32 knockedBitCount; /* -> gPropKnockedBitCount */
    /* 0x48 */ u32 sectionInit[1]; /* one word per section (gTrackSectionInit, gSectionObjCountBuf) */
} TrackDesc;

/* Track sections and the load window (0x80048430-0x80049620) */
extern s32 TrackSectionAt(float x, float z, s32 index); /* section id */
extern TrackSection *gTrackSections; /* the track's section table */
extern s32 gTrackSectionCount;
extern s32 gWindowAheadCount[]; /* per player: sections marked ahead */
extern s32 gWindowBackCount[]; /* per player: sections marked behind */
extern s32 gWindowAheadEndId[]; /* per player: id of gWindowAheadEnd */
extern s32 gWindowBackEndId[]; /* per player: id of gWindowBackEnd */
extern TrackSection *gWindowAheadEnd[]; /* per player: last section marked ahead */
extern TrackSection *gWindowBackEnd[]; /* per player: last section marked behind */
extern TrackSection *gPlayerSection[]; /* per player: current section */
extern TrackSection *gStepSection; /* TrackSectionStep result; CollPointInFace reuses the word for the hit model's vertex base */
extern s32 gWindowForward[]; /* per player: 1 = the window looks ahead */
extern s32 TrackSectionStep(TrackSection *record, s32 x, s32 z); /* +1/-1 stepped forward/back (gStepSection), 0 inside */
extern s32 TrackObjSectionAt(SceneObject *object, s32 index); /* section id */
extern void TrackMarkWindow(TrackSection *center, s32 slot, s32 mode);
extern SceneObject *TrackObjCreate(TrackItem *item); /* ObjAlloc plus the track object sheet */
extern void TrackSpawnPlacements(u32 *list); /* {count, then item pointer and tag pairs} */
extern void TrackSpawnSection(TrackSectionData *data, u32 id);

/* ---- Track, path and race-flow globals ---- */

/* AI pacing per AI place (8 rows). */
extern TrackAiPaceRow gAiPaceTable[];

/* From the track descriptor (TrackLoad). */
extern s32 gNumPaths;
extern TrackPath **gPaths; /* gNumPaths racing paths */
extern s32 gPathDirection; /* 1: travel toward higher path points; else reversed, edges swapped */
extern s32 gTrackStartSection; /* start section index */
extern s32 gStartLineDist; /* progress at the start line (racers start there) */
extern s32 gFinishLinePos; /* path base that counts a lap */
extern s32 gTrackFinishSection; /* (medium) AI final-stretch lap test */

/* Per surface: nonzero for loose ground (wheel spray, surface sound). */
extern const s8 gSurfaceLooseFlags[];

#endif
