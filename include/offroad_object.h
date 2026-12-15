#ifndef OFFROAD_OBJECT_H
#define OFFROAD_OBJECT_H

#include "offroad_track.h"

/*
 * Scene-object behaviours and the scheduler tasks that run them.
 *
 * Every task is a scheduler item (OffroadSchedulerItem, 0x4B0 bytes): the
 * five-word head below, then task words from 0x14 whose meaning depends on
 * the task's code, then the saved registers at 0x68. Object behaviours keep
 * their object at 0x14 (ObjStartTask links task->obj and obj->task). The
 * per-kind types below repeat the head and name the words that kind uses.
 */

/* The scheduler head (OffroadSchedulerItem 0x00-0x13). callback is the
 * resume point: TaskSetNext(task->callback, n) runs the same step again
 * after n ticks (-1 ends the task). */
#define GAME_TASK_HEAD \
    /* 0x00 */ struct GameTask *next; \
    /* 0x04 */ u32 callback; \
    /* 0x08 */ u32 entry; \
    /* 0x0C */ u32 classMask; \
    /* 0x10 */ s32 delay;

/* A task that only uses the head (DemoRaceStartTask). */
typedef struct GameTask {
    GAME_TASK_HEAD
} GameTask; /* 0x14 bytes seen */

/* The running task, set by the scheduler before it resumes a task's step.
 * Each step reads it as the record its task was created with (the head
 * plus the task words that task's code uses): TASK_CTX(T) is that view.
 * Retail loads the same pointer for every view. */
extern GameTask *gCurrentTask;
#define TASK_CTX(T) ((T *)gCurrentTask)

/* Tasks started for a player: the camera-mode tasks (RacerStartSpinOut
 * and 80003CC8 pass RacerPlayerIndex()) and the marker HUD task, which
 * indexes viewDepth and gPlayerRacers by it. */
typedef struct PlayerTask {
    GAME_TASK_HEAD
    /* 0x14 */ s32 player;
} PlayerTask;

/* FinishLoopSoundStep: the looping finish sound's slot. */
typedef struct SoundLoopTask {
    GAME_TASK_HEAD
    /* 0x14 */ u32 handle;
} SoundLoopTask;

/* PickupSpawnTask: ticks since the last random pickup (fires at 600). */
typedef struct PickupTask {
    GAME_TASK_HEAD
    /* 0x14 */ s32 timer;
} PickupTask;

/* One timed pickup in gPickupSchedule (PickupSpawnTask); a group's
 * variants follow it. time 0 ends the schedule. */
typedef struct PickupEvent {
    /* 0x00 */ s32 time; /* track section it is due before */
    /* 0x04 */ float x;
    /* 0x08 */ float z;
    /* 0x0C */ s32 kind; /* indexes gPickupVariantCounts */
} PickupEvent; /* 0x10 bytes */

/* The default object task (the one ObjSpawnDropAtCurrent attaches, and the
 * knocked/falling prop physics): velocity, spin per axis, landing sound,
 * ground contact. Behaviour threads use their own layouts below. */
struct SceneTask {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ float vel[3]; /* per tick; ObjEmitLaunchedPiece sets the launch velocity */
    /* 0x24 */ float spin[3]; /* angle rate per axis; ObjSettleSpin writes x and z */
    /* 0x30 */ s32 sound;
    /* 0x34 */ s32 volume;
    /* 0x38 */ s32 cell;
    /* 0x3C */ void *tri;
    /* 0x40 */ s32 surface;
    /* 0x44 */ float ground;
    /* 0x48 */ float *pos;
    /* 0x4C */ s32 settleTicks; /* ObjSettleSpin spreads the settle angles over this many ticks (the fall threads keep a float bounce factor here) */
    /* 0x50 */ u8 pad50[0x10];
    /* 0x60 */ s32 startKind; /* 2: behaviour task started with a sound zone (ObjStartThreadSoundZone, ObjStartTaskSoundZone); no reader found */
};
typedef struct SceneTask SceneTask;

/* The falling-object threads (ObjBounceRun, ObjDebrisTask, ObjDropTask):
 * SceneTask's layout up to 0x48, then the bounce state. Each landing scales
 * the bounce speed (bounce.factor starts as vel[1]); ObjBounceRun then puts
 * the settle tick count in the same word for ObjSettleSpin (SceneTask's
 * settleTicks). In flag-2 sections ObjBounceRun tracks how far the box sinks
 * below the ground between frames (prevDepth, depthDelta). */
typedef struct ObjBounceCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ float vel[3]; /* per tick */
    /* 0x24 */ float spin[3]; /* angle rate per axis */
    /* 0x30 */ s32 sound; /* played at each bounce if > 0 */
    /* 0x34 */ s32 volume; /* drops by 16 per bounce, down to 32 */
    /* 0x38 */ s32 cell;
    /* 0x3C */ TrackItem *tri; /* ground item hit by CollGroundHeightSkip */
    /* 0x40 */ s32 surface;
    /* 0x44 */ float ground; /* ground height under the object */
    /* 0x48 */ float *pos; /* lowest box corner (ObjBoxLowestCorner) */
    /* 0x4C */ union {
        float factor; /* bounce speed, scaled at each landing */
        s32 settleTicks; /* ObjBounceRun, once settling */
    } bounce;
    /* 0x50 */ float prevDepth;
    /* 0x54 */ float depthDelta;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 hidden; /* ObjDropTask: 1 after a frame off the active
                            * list; freed after a second one (2 players) */
} ObjBounceCtx;

/* ObjSlideTask: the falling-object layout with the trail spawner's state
 * at 0x30/0x34. */
typedef struct ObjSlideTrailCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ float vel[3]; /* 26 per tick along the yaw; x4 on a boost item */
    /* 0x24 */ float spin[3];
    /* 0x30 */ s32 spawn; /* next gSlideSpawnTemplates index (0-3), -1 before the first trail object */
    /* 0x34 */ s32 misses; /* frames with no ground; the task ends at 11 */
    /* 0x38 */ s32 cell;
    /* 0x3C */ TrackItem *tri; /* ground item hit by CollGroundHeightSkip */
    /* 0x40 */ s32 surface;
    /* 0x44 */ float ground;
    /* 0x48 */ float *pos;
    /* 0x4C */ float bounce;
} ObjSlideTrailCtx;

/* ObjHopTask: the falling-object layout with the object's home cell at
 * 0x30 (it returns there after each hop). */
typedef struct ObjHopCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ float vel[3];
    /* 0x24 */ float spin[3];
    /* 0x30 */ s32 home; /* cell of the placement */
    /* 0x34 */ s32 unk34;
    /* 0x38 */ s32 cell;
    /* 0x3C */ TrackItem *tri;
    /* 0x40 */ s32 surface;
    /* 0x44 */ float ground;
    /* 0x48 */ float *pos;
    /* 0x4C */ float bounce;
} ObjHopCtx;

/* ObjTumbleTask: the falling-object layout, with the words from 0x48
 * reused once it lands and rocks itself flat (ObjSettleSpin): the per-step
 * spin x and z increments and the settle tick count. */
typedef struct ObjTumbleCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ float vel[3];
    /* 0x24 */ float spin[3];
    /* 0x30 */ s32 sound;
    /* 0x34 */ s32 volume;
    /* 0x38 */ s32 cell;
    /* 0x3C */ TrackItem *tri;
    /* 0x40 */ s32 surface;
    /* 0x44 */ float ground;
    /* 0x48 */ union {
        float *pos; /* lowest box corner while falling */
        float dspinx; /* spin x step while settling */
    } u48;
    /* 0x4C */ float bounce;
    /* 0x50 */ float dspinz; /* spin z step while settling */
    /* 0x54 */ union {
        float tilt;
        s32 count; /* settle steps left */
    } u54;
} ObjTumbleCtx;

/* ObjFlyBankTask's thread. */
typedef struct ObjFlyBankCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 dist; /* distance flown; ends at 80000 */
    /* 0x1C */ s32 bank; /* yaw turned so far, past 35200 */
} ObjFlyBankCtx;

/* ObjFlySpinTask's thread. */
typedef struct ObjFlySpinCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 dist; /* distance flown; ends at 51200 */
    /* 0x1C */ s32 sound; /* slot of sound 87, 0 until started */
} ObjFlySpinCtx;

/* ObjMoveStraight's task (ObjMoveStraightTask / ObjMoveStraightFlipTask). */
typedef struct ObjMoveCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 distance; /* start distance behind the racers, then distance moved */
    /* 0x1C */ s32 cell; /* track cell, counted in gSectionObjCounts */
    /* 0x20 */ s32 groundHit; /* ground shape hit by CollGroundHeightSkip; ObjFindTaggedInList's key */
    /* 0x24 */ s32 groundKey; /* CollGroundHeightSkip's last-hit key, -1 at start */
    /* 0x28 */ s32 vx; /* per tick */
    /* 0x2C */ s32 speed;
    /* 0x30 */ s32 vz;
} ObjMoveCtx;

/* ObjDrift's task (ObjDriftForwardTask / ObjDriftAlongMtxTask). */
typedef struct ObjDriftCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 timer; /* 40000 countdown, less elapsed * rate per frame */
    /* 0x1C */ s32 offset; /* start distance behind the racers (n * 32) */
    /* 0x20 */ s32 vx; /* per tick */
    /* 0x24 */ s32 vy;
    /* 0x28 */ s32 vz;
} ObjDriftCtx;

/* The keyframe follower's view of its task (ObjFollowKeyframes): the
 * ObjKeyPathCtx layout with the keys as a float list. Point-list followers
 * (ObjFollowPoints) use ObjPointPathCtx. */
typedef struct ObjKeyCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 timer; /* ticks into the current key */
    /* 0x1C */ float *keys;
    /* 0x20 */ s32 count;
    /* 0x24 */ s32 frame; /* current key */
    /* 0x28 */ s32 cell; /* CollGroundHeightSkip's cell (starts as the tag's section byte) */
    /* 0x2C */ s32 groundHit; /* ground shape hit; ObjFindTaggedInList's key */
    /* 0x30 */ s32 groundKey; /* CollGroundHeightSkip's last-hit key, -1 at start */
} ObjKeyCtx;

/* ObjFlyPathStartTask / ObjFlyPathStep. */
typedef struct ObjFlyPathCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ u32 section; /* the object's track section; ObjFlyPathStep keeps it as the cell */
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 exitTurn; /* ObjFlyPathExit turns the yaw by up to 30 degrees */
    /* 0x28 */ TrackItem *groundHit; /* CollGroundHeight's hit item (ObjFlyPathStep) */
    /* 0x2C */ float speed;
    /* 0x30 */ s32 soundStarted; /* ObjFlyPathStep starts ObjFlySoundTask once */
    /* 0x34 */ s32 groundKey; /* CollGroundHeight's last-hit key, -1 at start */
    /* 0x38 */ s32 count;
    /* 0x3C */ TrackObjPoint *path; /* the points after gFlyPathPoints' count word */
    /* 0x40 */ s32 idx;
} ObjFlyPathCtx;

/* An object walking a keyframe path: ObjPathLeaderTask and
 * ObjPathFollowerATask/BTask fill it, ObjPathLeaderWaitRacer and
 * ObjPathFollowerWaitLead start it, ObjPathLeaderStep and
 * ObjPathFollowerStep (ObjFollowKeyframes) run it. */
typedef struct ObjKeyPathCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 timer;
    /* 0x1C */ TrackObjKey *path; /* after the list's count word */
    /* 0x20 */ volatile s32 count; /* volatile: retail reloads it for the last-node index */
    /* 0x24 */ s32 idx;
    /* 0x28 */ s32 section; /* CollGroundHeightSkip's cell (starts as the tag's section byte); ORed into the tag */
    /* 0x2C */ TrackItem *groundHit;
    /* 0x30 */ s32 groundKey; /* CollGroundHeightSkip's last-hit key, -1 at start */
    /* 0x34 */ s32 sound;
} ObjKeyPathCtx; /* 0x38 bytes */

/* The path spawner's task (ObjPathSpawnerTask fills it, ObjPathSpawnerStep
 * runs it): the key-path follower's words (ObjFollowKeyframes), then two
 * timetables of key indexes (ObjPathSpawnerTask points them at
 * gPathSpawnerSoundTimes and gPathSpawnerDropTimes) and the shedding flag. */
typedef struct ObjPathSpawnerCtx {
    ObjKeyPathCtx path; /* path.sound: slot of sound 84, 0 when it may start */
    /* 0x38 */ s32 *soundTimes; /* next index that toggles path.sound */
    /* 0x3C */ s32 shedding;
    /* 0x40 */ s32 *dropTimes; /* next index that toggles shedding */
} ObjPathSpawnerCtx;

/* An object walking a list of points (12-byte positions, no rotation):
 * ObjSpinPathTask fills it, ObjSpinPathStep runs it through ObjFollowPoints.
 * The ObjKeyPathCtx layout with points in place of keyframes. */
typedef struct ObjPointPathCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 timer; /* ticks into the current point */
    /* 0x1C */ RacerVec3 *points; /* after the list's count word */
    /* 0x20 */ s32 count;
    /* 0x24 */ s32 idx; /* current point */
    /* 0x28 */ s32 section; /* CollGroundHeightSkip's cell (starts as the tag's section byte) */
    /* 0x2C */ TrackItem *groundHit; /* ground shape hit; ObjFindTaggedInList's key */
    /* 0x30 */ s32 groundKey; /* CollGroundHeightSkip's last-hit key, -1 at start */
} ObjPointPathCtx;

/* ObjMoveForwardTask fills it once a player is near, ObjMoveForwardStep
 * runs it: the object drives along its heading over the ground. */
typedef struct ObjMoveForwardCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 section; /* CollGroundHeight's cell (starts as the tag's section byte); ORed into the tag */
    /* 0x20 */ s32 dist; /* distance moved, whole units */
    /* 0x24 */ TrackItem *groundHit; /* ground shape hit; ObjFindTaggedInList's key */
    /* 0x28 */ s32 groundKey; /* CollGroundHeight's last-hit key, -1 at start */
} ObjMoveForwardCtx;

/* ObjFlySoundTask / ObjFlySoundWait / ObjFlySoundStop. */
typedef struct ObjFlySoundCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ u32 handle; /* slot of sound 0x57 */
} ObjFlySoundCtx;

/* ObjRiseLoopTask's steps (ObjRiseReset / ObjRiseDelay / ObjRiseStep). */
typedef struct ObjRiseCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ u32 section; /* OBJ_SECTION of the object */
    /* 0x1C */ u32 idx; /* placement index (OBJ_TAG_INDEX), then the items left after it */
    /* 0x20 */ TrackItem *points; /* the section's item list, walked as a point path */
    /* 0x24 */ float speed; /* rise per tick */
    /* 0x28 */ s32 timer;
    /* 0x2C */ s32 homeSlot; /* the object's slot, restored by ObjRiseDelay */
} ObjRiseCtx;

/* ObjSlideLoopFastTask / ObjSlideLoopSlowTask (then ObjSlideLoopReset):
 * an object that slides along its section's item list. */
typedef struct ObjSlideCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ u32 section; /* OBJ_SECTION of the object */
    /* 0x1C */ u32 idx; /* placement index, then the items left after it */
    /* 0x20 */ TrackItem *points; /* the section's item list */
    /* 0x24 */ float dist; /* run so far (ObjSlideLoopStep) */
    /* 0x28 */ s32 cell; /* CollGroundHeightSkip's cell */
    /* 0x2C */ u32 homeSlot; /* copy of the object's slot word */
    /* 0x30 */ s32 groundHit;
    /* 0x34 */ s32 curSlot;
    /* 0x38 */ s32 groundKey; /* -1 at each restart */
    /* 0x3C */ u32 window; /* players within progress - window .. + window / 8 start the run; 0xC800 fast, 0x7D00 slow */
    /* 0x40 */ float runDist; /* restart once dist reaches it; 11520 fast, 8960 slow */
    /* 0x44 */ float velX;
    /* 0x48 */ float speed; /* 78.2 fast */
    /* 0x4C */ float velZ;
} ObjSlideCtx;

/* ObjDelayedFlyTask / ObjDelayedFlyWait / ObjFlyStraightStep, and the
 * cell fliers (ObjCellFlyTask / ObjCellFlyWait / ObjFlyClimbStep). */
typedef struct ObjDelayedFlyCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ float dist; /* distance flown; ends at 38400 */
    /* 0x1C */ u32 sound; /* slot of sound 138 (141 for ObjFlyClimbStep) */
    /* 0x20 */ u32 section; /* OBJ_SECTION of the object */
    /* 0x24 */ s32 homeSlot; /* the object's slot, cleared while it waits and restored at the start */
    /* 0x28 */ s32 timer; /* ObjDelayedFlyWait's 40-tick countdown */
} ObjDelayedFlyCtx;

/* ObjPathEndEmitterTask's steps (ObjEmitLaunchedPiece); also the task of
 * ObjPathEndHideTask and ObjPathEndAppearStep. */
typedef struct ObjEmitterCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 section;
    /* 0x1C */ s32 homeSlot; /* saved slot, restored by ObjPathEndEmitterWait */
    /* 0x20 */ s32 homePrevSlot; /* saved prevSlot */
    /* 0x24 */ s32 angle; /* launch heading */
} ObjEmitterCtx;

/* ObjToppleTask / ObjToppleDelay / ObjToppleStep. */
typedef struct ObjToppleCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ float speed; /* fall rate, accelerating */
    /* 0x1C */ float angle; /* pitch, from the object's angle[0] */
    /* 0x20 */ s32 timer; /* 58-tick delay (ObjToppleDelay), then the bounce count */
    /* 0x24 */ u32 section;
    /* 0x28 */ s32 sound;
} ObjToppleCtx;

/* ObjSpinWithChildTask: four states (two timed spins, a rise and a fall)
 * with a spawned child that follows the object. */
typedef struct ObjSpinChildCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ struct SceneObject *child;
    /* 0x1C */ s32 timer;
    /* 0x20 */ s32 state;
    /* 0x24 */ s32 height;
} ObjSpinChildCtx; /* 0x28 bytes */

/* RacerSurfaceSoundTask (a PlayerTask extended): voice 1 plays the slide,
 * brake or skid sound, voice 2 the rolling surface sound. */
typedef struct RacerSurfaceSoundCtx {
    GAME_TASK_HEAD
    /* 0x14 */ s32 player;
    /* 0x18 */ s32 timer; /* keeps voice 1 for 10 ticks after its sound stops */
    /* 0x1C */ s32 voice1;
    /* 0x20 */ s32 id1;
    /* 0x24 */ s32 vol1;
    /* 0x28 */ s32 voice2;
    /* 0x2C */ s32 id2;
    /* 0x30 */ s32 vol2;
} RacerSurfaceSoundCtx; /* 0x34 bytes */

/* ObjHoverRunTask / ObjHoverRunWait / ObjHoverRunStep. */
typedef struct ObjHoverCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ float dist; /* distance run */
    /* 0x1C */ u32 sound; /* slot of sound 129 */
    /* 0x20 */ u32 section; /* cell passed to CollGroundHeightSkip */
    /* 0x24 */ u32 groundHit; /* ground shape hit */
    /* 0x28 */ u32 groundKey; /* last-hit key, -1 at start */
    /* 0x2C */ float speed; /* random, negative */
} ObjHoverCtx;

/* One sound zone (0x24 bytes): the zone plays `sound` while the camera's
 * track distance to the object (or to the task's target) is in [lo, hi),
 * fading in over fadeLo/fadeHi. Flags: 1 also fade by the height between
 * the object and the player trucks, 2 duck the music, 4 measure from the
 * task's target, not the object. */
typedef struct SoundZone {
    /* 0x00 */ s32 sound;
    /* 0x04 */ u32 flags;
    /* 0x08 */ s32 hi;
    /* 0x0C */ s32 lo;
    /* 0x10 */ s32 fadeHi;
    /* 0x14 */ s32 fadeLo;
    /* 0x18 */ float scaleHi;
    /* 0x1C */ float scaleLo;
    /* 0x20 */ float max;
} SoundZone; /* 0x24 bytes */

/* The sound-zone task's words from 0x14 (ObjSoundZoneTask /
 * ObjSoundZoneStep / ObjSoundZoneEnd address them as one block). */
typedef struct SoundZoneState {
    /* 0x00 */ struct SceneObject *obj;
    /* 0x04 */ s32 wait; /* task class: end once no such task runs */
    /* 0x08 */ SoundZone *zones;
    /* 0x0C */ s32 zone; /* current entry in zones */
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 handle; /* sound slot */
    /* 0x18 */ s32 sound; /* id playing in that slot */
    /* 0x1C */ s32 volume;
    /* 0x20 */ s32 target; /* track distance to measure from (zone flag 4) */
} SoundZoneState;

/* The sound-zone task; SoundZoneTaskFind matches it by d.zones. */
typedef struct SoundZoneCtx {
    GAME_TASK_HEAD
    /* 0x14 */ SoundZoneState d;
    /* 0x38 */ u8 pad38[0x28];
    /* 0x60 */ s32 startKind; /* 1, set by ObjStartThreadSoundZone / ObjStartTaskSoundZone (SceneTask.startKind) */
} SoundZoneCtx;

/* The knocked-prop fall threads (PropFallTask, PropFallAngledTask): the
 * starter leaves the fall heading at 0x18; the thread then reuses the
 * word for the degrees fallen so far. */
typedef struct PropFallCtx {
    GAME_TASK_HEAD
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ union {
        s32 angle;
        float dist;
    } u18;
} PropFallCtx;

/* An object animation state (0x14 bytes): AnimInitPool links 200 of them
 * into gAnimFreeList; AnimStart pushes one onto gAnimActiveList for an
 * object and script, AnimTask runs the script, and AnimFind/AnimStop look
 * one up by its object. */
typedef struct AnimState {
    /* 0x00 */ struct AnimState *next;
    /* 0x04 */ struct SceneObject *obj;
    /* 0x08 */ s32 timer; /* ticks until the next op; while negative (bit 31) the script holds */
    /* 0x0C */ s32 pc; /* current (op, arg) pair */
    /* 0x10 */ s32 *script; /* [0] = op count, then (op, arg) pairs */
} AnimState; /* 0x14 bytes */

/* A particle's sprite: a scene object (same 0x60-byte layout) whose owner
 * and wheel words hold pointers and whose task word holds its animation. */
typedef struct ParticleSprite {
    /* 0x00 */ struct ParticleSprite *next; /* on its wheel's pending list */
    /* 0x04 */ struct SceneObject *listNext;
    /* 0x08 */ struct SceneObject *owner; /* object it was spawned from */
    /* 0x0C */ struct SceneObject *link;
    /* 0x10 */ BodyWheel *wheel; /* body wheel whose sprite list (BodyWheel.sprites) it joins */
    /* 0x14 */ u32 flags;
    /* 0x18 */ u32 tag; /* serial << 16 | 0x1000 | particle flags (ParticleAlloc):
                         * 1, 2, 0x10, 0x20 drift and gravity; 4 linked as
                         * a normal object (freed with ObjFree), not on the
                         * wheel list; 8 moves by velocity alone */
    /* 0x1C */ s32 kind;
    /* 0x20 */ s32 progress;
    /* 0x24 */ s32 cameraDelta;
    /* 0x28 */ s32 viewDepth[2]; /* render loop's depth key per view; reset to -1 each frame */
    /* 0x30 */ RacerVec3 pos;
    /* 0x3C */ s32 angle[3];
    /* 0x48 */ s32 paletteTable; /* u32 palette offsets in colours, indexed by face byte 1 */
    /* 0x4C */ s32 paletteBase; /* RGBA5551 palettes: palette = base + 2 * table[i] */
    /* 0x50 */ s32 imageBase; /* CI4 image: image = base + 128 * face row */
    /* 0x54 */ u32 *model; /* animation script given to AnimStart */
    /* 0x58 */ AnimState *anim;
    /* 0x5C */ u32 alpha;
} ParticleSprite; /* 0x60 bytes */

/* A live particle (gParticleList / gParticleFree, 0x28 bytes). */
typedef struct Particle {
    /* 0x00 */ struct Particle *next;
    /* 0x04 */ ParticleSprite *sprite;
    /* 0x08 */ RacerWheel *wheel; /* racer wheel it trails (ParticleInitWheel) */
    /* 0x0C */ float x; /* offset from the wheel's worldPos */
    /* 0x10 */ float y;
    /* 0x14 */ float z;
    /* 0x18 */ float vx;
    /* 0x1C */ float vy;
    /* 0x20 */ float vz;
    /* 0x24 */ s32 age; /* frames unseen in two-player mode */
} Particle; /* 0x28 bytes */

/* gObjBehaviorMap entry: an object tag and its starter. */
typedef struct ObjBehaviorEntry {
    /* 0x00 */ u32 tag; /* 0xFFFF ends the map */
    /* 0x04 */ u32 starter; /* index into gObjBehaviorStarters */
} ObjBehaviorEntry;

/* An object template (ObjAlloc, ObjAllocClear, ObjAllocIndexed): the new
 * object's flags and model. */
typedef struct ObjTemplate {
    /* 0x00 */ u32 flags;
    /* 0x04 */ struct SceneModel *model;
} ObjTemplate;

/* gObjTemplates entry: the template is at base + offset. */
typedef struct ObjTemplateEntry {
    /* 0x00 */ u32 base;
    /* 0x04 */ u32 offset;
} ObjTemplateEntry;

/* A node of the objects' double lists (gObjPersistentList, gObjList100,
 * gObjList200; ObjListPushDouble, ObjDListUnlink): the SceneObject itself,
 * whose listNext (0x04) is the next node and whose 0x08 word
 * (SceneObject.slot) points back at the previous one. The list heads are
 * sentinel nodes (first node at +4). */
typedef struct ObjDListNode {
    /* 0x00 */ u32 unk0; /* SceneObject.next (the main list) */
    /* 0x04 */ struct ObjDListNode *next;
    /* 0x08 */ struct ObjDListNode *prev;
} ObjDListNode;

/* Object flags, animation scripts and behaviour tasks (0x80004000-0x8002FCD4) */
extern u32 gObjFlagActive; /* object flag mask (0x80000000): on the active list */
extern u32 gObjFlagHasTask; /* object flag mask: word 0x58 links a behaviour task */
extern AnimState *AnimStart(SceneObject *object, s32 *script);
extern AnimState *AnimFind(SceneObject *object);
extern AnimState *AnimStop(SceneObject *object); /* callers ignore the result */
extern void RacerHitObjStub(SceneObject *object, Racer *racer); /* empty; callers pass both */
extern s32 SoundPlayAtObject(s32 soundId, SceneObject *object, s32 level);
extern s32 ObjStartBehavior(SceneObject *object);
extern void ObjKillTask(SceneObject *object);
extern void ObjMoveStraight(SceneObject *object, ObjMoveCtx *ctx);
/* tmpl: the ObjTemplate given to ObjAlloc (callers hold templates as
 * words or byte arrays, so the parameter stays untyped). */
extern SceneObject *ObjSpawnDropAt(void *tmpl, s32 slot, SceneObject *source);
extern SceneObject *ObjSpawnDropAtCurrent(void *tmpl, s32 slot);
extern SoundZone *gSoundZoneFindKey; /* zone list SoundZoneTaskMatch compares with task word 7 */
/* The ObjSoundZoneTask whose word 7 is zones (TaskFindIf's result; retail's
 * callers test it). */
extern OffroadSchedulerItem *SoundZoneTaskFind(SoundZone *zones);
extern s32 *gSectionObjCounts; /* objects per track section (gSectionObjCountBuf) */
/* Texture bindings of the two object sheets ([0] common, [1] the track's),
 * stored to SceneObject.paletteTable / paletteBase by the debris spawners. */
extern s32 gObjSheetPaletteTables[2];
extern s32 gObjSheetPaletteBases[2];
extern s32 gParticlePaletteTable; /* SceneObject.paletteTable of particles and drops */
extern ObjTemplate gFxPuffTemplate; /* fx-sheet clone template (path puffs, debris) */
extern SceneObject *gPropObjList; /* props searched by tag when a loose prop is hit */
extern SceneObject *gTrackObjList; /* knockable trackside objects (next at +4) */
extern float *gObjSlotRotMtx[16]; /* one-shot rotation matrices by object slot */
extern ObjBehaviorEntry *gObjBehaviorMap; /* the track's (key, starter) pairs, 0xFFFF-ended */

/* Object pool, lists and spawning (0x80044300-0x8004CDD0) */
extern void ObjFree(SceneObject *object);
extern void ObjRelease(SceneObject *object);
extern u32 gObjFlagHasAnim; /* object flag mask (0x04000000) */
extern u32 gObjFlagPersistent; /* object flag mask (0x10000000) */
extern s32 gPickupCount; /* pickups on the track (spawn cap 15) */
extern void ObjListPushDouble(ObjDListNode *head, ObjDListNode *node);
extern void ObjDListUnlink(ObjDListNode *node);
extern u32 gObjChildLinked[]; /* list sentinel: flag-0x800 objects whose parent resolved; head (listNext) at word 1 */
extern u32 gPickupList[]; /* list sentinel: flag-0x400 objects (pickups); head (listNext) at word 1 */
extern void ObjListResolveIds(SceneObject *list, s32 count, s32 windowSpan, s32 index);
extern void ObjChildrenResolve(SceneObject *list, SceneObject *destination, s32 count, s32 unusedSpan);
extern void ObjListRelink(u32 skipMask, SceneObject *list, s32 axis);
extern SceneObject *gObjActiveList; /* head of the active object list; (SceneObject *)&gObjActiveList is its sentinel */
extern SceneObject *gObjFreeList; /* free 0x60-byte objects, linked by next */
extern PickupEvent *gPickupSchedule; /* next timed pickup of the track's schedule */
extern RacerVec3 gPickupScratchVec; /* PickupSpawnAhead edge offset, PickupSpawnRing ground normal */
extern u8 *gPickupPaletteBases[4]; /* by pickup kind: HUD sheet palettes */
extern SceneObject *PickupSpawnAhead(s32 kind);
extern SceneObject *PickupSpawnRing(float x, float z, s32 startCell, s32 kind, u32 count); /* returns the last object, 0 on failure */
extern SceneObject *gObjList1000Ptr; /* points at the flag-0x1000 list sentinel (gTrackObjSentinel) */
extern SceneObject *gObjUnlinkedListPtr; /* points at the sentinel of 0x800 objects still waiting for their link */
extern void ObjSubListFreeTagged(SceneObject *list, u32 id, u32 mask); /* frees objects with (tag & mask) == id */
extern SceneObject *ObjListMoveToLinked(SceneObject *object);
extern s32 ObjActivateInside(s32 axis); /* returns the number of objects activated */
extern void ObjResolveLinks(s32 searchCount, s32 index);

/* Object pool and lists, particles, markers. */
extern SceneObject *gVehObjFreeList; /* free 0xEC truck bodies, chained through next */
extern void *ObjAlloc(u32 *template); /* pool object filled from the template words (SceneObject or ParticleSprite), 0 when the pool is empty */
extern SceneObject *ObjAllocIndexed(s32 index); /* ObjAlloc from gObjTemplates[index] */
extern void ObjAdd(SceneObject *object);
extern void ObjLink(SceneObject *object); /* onto the list its flags select */
extern void ObjListPush(SceneObject *head, SceneObject *node);
extern void ObjAddDormant(SceneObject *object);
extern SceneObject *ObjCloneAttached(SceneObject *parent);
extern SceneObject *gObjLastAlloc; /* last object ObjAlloc/VehObjAlloc handed out */
extern SceneObject *gObjDormantHead; /* head of the dormant list; (SceneObject *)&gObjDormantHead is its sentinel */
extern u32 gTrackObjSentinel[]; /* list sentinel: flag-0x1000 track objects; head (listNext) at word 1 */
extern u32 gObjOrphanList[]; /* list sentinel: flag-0x800 objects whose parent is unresolved; head (listNext) at word 1 */
extern SceneObject *gPickupListPtr;
extern SceneObject *gObjLinkedListPtr;
extern SceneObject *gMarkers[]; /* the four marker objects */
extern u32 *ParticleSpawnSurface(Racer *racer, u32 slot);
extern s32 gNumParticles;
extern Particle *ParticleAlloc(ParticleSprite *object, SceneObject *owner, u32 flags); /* owner: a truck body (its object head) */
extern ParticleSprite *ParticleSpawnAt(struct RacerBody *owner, RacerVec3 *velocity);
extern u32 ObjFindTagged(u32 id, u32 now); /* the active object tagged id when a player is near section now, else id */
extern u32 ObjFindTaggedInList(TrackItem *item, s32 id, u32 position, u32 flags); /* the linked object tagged id, else id */

/* Placed props and object motion helpers (0x800495D0-0x8004C190) */
extern void PropMarkKnocked(u32 kind, s32 angle); /* kind: the prop index is its high half */
extern s32 gPropKnockedAngle[]; /* per prop: the angle it was knocked at */
extern u32 gPropKnockedBits[]; /* bit per placed prop: knocked down */
extern float gObjRotMtx[3][4]; /* object rotation (3x4) multiplied into the view by ObjDrawAll */
extern RacerVec3 gObjBoxCorners[8]; /* transformed bounding-box corners (ObjBoxLowestCorner) */
extern void ObjGroundTiltAngles(SceneObject *object, SceneTask *ctx, float *pitchOut, float *rollOut); /* ctx->vel holds the ground normal */
extern s32 ObjSettleSpin(SceneObject *object, SceneTask *ctx); /* returns the settle ticks */
extern void ObjRailBounce(TrackItem *item, SceneObject *object, SceneTask *ctx);
extern void ObjSpinBoost(SceneTask *ctx, float factor);
extern RacerVec3 gObjGroundNormal; /* ground-normal out-parameter of the object bounce/drop tasks */

#endif
