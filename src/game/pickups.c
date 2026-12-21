/* Boot flags, race rewards and pickups (0x80045940-0x80046700).
 * One retail object: a pad word follows it. */
/* module: 0x80045940 0x80046700 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_rewards.h"
#include "offroad_race.h"
#include "offroad_draw.h"
#include "offroad_scheduler_matching.h"
#include "offroad_track.h"
#include "offroad_scene.h"
#include "offroad_collision.h"
#include "offroad_camera.h"

extern s32 gRewardResetFlag0;
extern s32 gRewardResetFlag1;
extern s32 gRewardResetFlag2;
extern s32 gRewardResetFlag3;
extern u32 gRumbleOnTimeHi; /* address of gRumbleOnTime[2..3] (s16 per port), cleared here as one word with the reward state; unclear */
extern u32 gRewardShownTail[8]; /* gRewardShown[1][0] onwards, but [4..7] run past that table (0x80102238..); only cleared here */
extern u32 gPickupSchedules[];
extern void PickupSpawnTask(void);
extern float gPickupKindOdds[];
extern s32 gPickupVariantCounts[];
extern float RandSigned(void);
extern float RandAbs(void);
extern RacerVec3 gPickupSpawnPos;
extern RacerVec3 *gPathEdgeB;
extern RacerVec3 *gPathEdgeA;
extern TrackPath *gCurPath;
extern void PathSelectCurrent(Racer *);
extern s32 RandRange(s32);
extern u32 gPickupTemplates[];
extern float gPickupRingX[];
extern float gPickupRingZ[];
extern u8 gPickupPaletteTable[];
extern float FloatRecipSafe(float);

/* Four words that are only ever cleared, here (no C code reads them). */
/* Reset the four process-wide runtime flags for this subsystem. */
void BootClearWriteOnlyFlags(void)
{
    gRewardResetFlag0 = 0;
    gRewardResetFlag1 = 0;
    gRewardResetFlag2 = 0;
    gRewardResetFlag3 = 0;
}

/* Empty stub; nothing calls it. */
void PickupsUnused1(void)
{
}

/* Empty stub; nothing calls it. */
void PickupsUnused2(void)
{
}

/* Empty stub; nothing calls it. */
void PickupsUnused3(void)
{
}

/* Race-state reset: clears flags, sets the four HUD buffer pointers and the
   two 4-word slot arrays, then picks the course value. */
void RaceRewardsReset(void)
{
    s32 i;
    u8 *base = (u8 *)gHudPaletteBase;
    gPickupCount = 0;
    gRumbleOnTimeHi = 0;
    gRewardShowing[1] = 0;
    gRewardShowing[0] = 0;
    gRewardTask[1] = 0;
    gRewardTask[0] = 0;
    gPickupPaletteBases[0] = base + 0x1e0;
    gPickupPaletteBases[1] = base + 0x240;
    gPickupPaletteBases[2] = base + 0x200;
    gPickupPaletteBases[3] = base + 0x260;
    for (i = 0; i < 4; i++) {
        gRewardShownTail[i] = gRewardShownTail[i + 4] = 0;
        
    }
    gPickupSchedule = (PickupEvent *)gPickupSchedules[gTrack]; /* table of schedule addresses */
}

/* Pickup task start step: clear context word 5, then run PickupSpawnTask once
   the race has started, else come back here next frame (context word 1). */
void PickupWaitTask(void)
{
    u32 *context = TASK_CTX(u32);
    context[5] = 0;
    if (gRaceStarted) TaskSetNext((u32)(unsigned long)PickupSpawnTask, 0);
    else TaskSetNext(context[1], 1);
}

/* Scheduler task: every 600 ticks (context timer), while gPickupCount < 15,
   on a coin flip pick a bucket from the gPickupKindOdds thresholds and pass it
   to PickupSpawnAhead. Then, if the next timed event in gPickupSchedule is due
   (before the leader's section + 4), spawn it (or one of its
   gPickupVariantCounts[kind] variants) and advance past the group when spawning
   succeeds or the event is overdue. Re-arms itself for the next tick. */
void PickupSpawnTask(void)
{
    s32 n;
    PickupEvent *event;
    float roll;

    TASK_CTX(PickupTask)->timer += gFrameTicks;
    if (TASK_CTX(PickupTask)->timer > 600) {
        TASK_CTX(PickupTask)->timer = 0;
        if (gPickupCount < 15 && RandSigned() < 0.5f) {
            n = 0;
            roll = RandAbs();
            while (gPickupKindOdds[n] < roll) {
                n++;
            }
            PickupSpawnAhead(n);
        }
    }
    if (gPickupSchedule->time != 0 && gPickupSchedule->time < gRacersByPlace[0]->section + 4) {
        event = gPickupSchedule;
        n = gPickupVariantCounts[event->kind];
        if (n != 0) {
            event += RandUpTo(n);
        }
        if (PickupSpawnRing(event->x, event->z, event->time, event->kind, 1) != 0
            || gPickupSchedule->time < gRacersByPlace[0]->section - 3) {
            gPickupSchedule += n + 1;
        }
    }
    TaskSetNext(TASK_CTX(PickupTask)->callback, 1);
}

/* Pick a spot ahead of the lead racer: walk 40 path points ahead in steps of
   10 (tracking the section via TrackSectionAt), then try a randomised point
   near edge A (toward outerLeft) and, if PickupSpawnRing accepts it, one near
   edge B (toward outerRight) up to a point further on. Returns the last object,
   or 0 when too far ahead or when a placement fails. */
SceneObject *PickupSpawnAhead(s32 kind)
{
    Racer *leader;
    s32 i;
    s32 cell;
    s32 end;
    s32 flag;
    float fraction;

    leader = gRacersByPlace[0];
    PathSelectCurrent(leader);
    i = leader->pathPoint;
    cell = leader->section;
    end = i + 40;
    do {
        i += 10;
        cell = TrackSectionAt((gPathEdgeA[i].x + gPathEdgeB[i].x) * 0.5f, (gPathEdgeA[i].z + gPathEdgeB[i].z) * 0.5f, cell);
    } while (i < end);
    if (gCurPath->dist[i] > gFinishLinePos + 0x1900) {
        return 0;
    }
    flag = gTrackSections[cell].flags & 2;
    gPickupSpawnPos.x = gPathEdgeB[i].x - gPathEdgeA[i].x;
    gPickupSpawnPos.z = gPathEdgeB[i].z - gPathEdgeA[i].z;
    gPickupScratchVec.x = gPickupSpawnPos.x * 0.4f;
    gPickupScratchVec.z = gPickupSpawnPos.z * 0.4f;
    if (flag) {
        gPickupSpawnPos.x = gPickupSpawnPos.x * 0.1f;
        gPickupSpawnPos.z = gPickupSpawnPos.z * 0.1f;
    } else {
        gPickupSpawnPos.x = (gCurPath->outerLeft[i].x - gPathEdgeA[i].x) * 0.25f;
        gPickupSpawnPos.z = (gCurPath->outerLeft[i].z - gPathEdgeA[i].z) * 0.25f;
    }
    gPickupSpawnPos.x -= gPickupScratchVec.x;
    gPickupSpawnPos.z -= gPickupScratchVec.z;
    fraction = RandAbs();
    gPickupSpawnPos.x = fraction * gPickupSpawnPos.x + gPickupScratchVec.x + gPathEdgeA[i].x;
    gPickupSpawnPos.z = fraction * gPickupSpawnPos.z + gPickupScratchVec.z + gPathEdgeA[i].z;
    if (PickupSpawnRing(gPickupSpawnPos.x, gPickupSpawnPos.z, cell, kind, 1) == 0) {
        return 0;
    }
    i += RandRange(1);
    gPickupSpawnPos.x = gPathEdgeB[i].x - gPathEdgeA[i].x;
    gPickupSpawnPos.z = gPathEdgeB[i].z - gPathEdgeA[i].z;
    gPickupScratchVec.x = gPickupSpawnPos.x * 0.4f;
    gPickupScratchVec.z = gPickupSpawnPos.z * 0.4f;
    if (flag) {
        gPickupSpawnPos.x = gPickupSpawnPos.x * 0.1f;
        gPickupSpawnPos.z = gPickupSpawnPos.z * 0.1f;
    } else {
        gPickupSpawnPos.x = (gCurPath->outerRight[i].x - gPathEdgeB[i].x) * 0.25f;
        gPickupSpawnPos.z = (gCurPath->outerRight[i].z - gPathEdgeB[i].z) * 0.25f;
    }
    gPickupSpawnPos.x += gPickupScratchVec.x;
    gPickupSpawnPos.z += gPickupScratchVec.z;
    fraction = RandAbs();
    gPickupScratchVec.x = fraction * gPickupSpawnPos.x + gPathEdgeB[i].x - gPickupScratchVec.x;
    gPickupScratchVec.z = fraction * gPickupSpawnPos.z + gPathEdgeB[i].z - gPickupScratchVec.z;
    return PickupSpawnRing(gPickupScratchVec.x, gPickupScratchVec.z, cell, kind, 1);
}

/* Spawn `count` objects of `kind` in a ring around (x, z) on the ground
   found by CollGroundHeight (radius: model radius + 96, offsets from the
   gPickupRingX/gPickupRingZ tables, height following the ground normal in
   gPickupScratchVec). Returns the last object, or 0 if there is no ground or an
   allocation fails. */
SceneObject *PickupSpawnRing(float x, float z, s32 startCell, s32 kind, u32 count)
{
    s32 none = -1;
    s32 zero = 0;
    s32 cell = startCell;
    float y;
    SceneObject *obj;
    u32 i;
    s32 slot;
    float invNormalY;
    float radius;
    float dx;
    float dz;

    y = CollGroundHeight(x, z, &cell, &gPickupScratchVec.x, (TrackItem **)&zero, &none); /* no cached item: zero is a word local */
    obj = 0;
    if (y == 1.17549421e-38f) {
        return 0;
    }
    i = 0;
    slot = ObjFindTagged(gCollHitCellIndex, cell);
    invNormalY = FloatRecipSafe(gPickupScratchVec.y);
    for (; i < count; i++) {
        obj = ObjAlloc((u32 *)gPickupTemplates[kind]); /* the table holds template addresses */
        if (obj == 0) {
            break;
        }
        obj->slot = slot;
        obj->kind = kind;
        obj->angle[0] = 0;
        obj->angle[2] = 0;
        obj->tag = (gPickupCount << 24) | (cell << 16) | 0x800;
        obj->paletteBase = (s32)gPickupPaletteBases[kind];
        obj->paletteTable = (s32)gPickupPaletteTable;
        obj->imageBase = gHudImageBase;
        radius = obj->model->max.x + 96.0f;
        dx = gPickupRingX[i] * radius;
        dz = radius * gPickupRingZ[i];
        obj->pos.x = x + dx;
        obj->pos.y = y + invNormalY * (dx * gPickupScratchVec.x + dz * gPickupScratchVec.z);
        obj->pos.z = z + dz;
        ObjAddDormant(obj);
    }
    return obj;
}

/* Reward banner task: shows player slot's total for reward kind (kind) at
   y 352 (one player) or 262 (two players, drawn only when gViewIndex != slot);
   when the timer runs out it clears that total and moves to the next
   kind with a nonzero total, or ends. */
void RewardDisplayTask(void) {
    int kind = ((RewardTask *)currentSchedulerItem)->kind;
    int slot = ((RewardTask *)currentSchedulerItem)->slot;
    int y;
    int numPlayers = gNumPlayers;
    RewardTask *task;
    if (numPlayers == 1 || gViewIndex != slot) {
        y = 262;
        if (numPlayers == 1) y = 352;
        TextSetFont(1);
        gTextPalette = 32;
        gTextFlags |= 4;
        TextDrawIntSuffix(256, y, gRewardShown[slot][kind], gRewardNames[kind]);
        TextSetFont(0);
    }
    task = (RewardTask *)currentSchedulerItem;
    task->timer -= gFrameTicks;
    if ((int)task->timer < 0) {
        gRewardShown[slot][kind] = 0;
        do {
            kind++;
            if (kind >= 4) kind = 0;
        } while (kind != task->kind && gRewardShown[slot][kind] == 0);
        if (gRewardShown[slot][kind] == 0) {
            gRewardShowing[slot] = 0;
            gRewardTask[slot] = 0;
            TaskSetNext((u32)currentSchedulerItem->callback, -1);
            return;
        }
        task->kind = kind;
        task->timer += 120;
    }
    TaskSetNext((u32)currentSchedulerItem->callback, 1);
}

/* Give a racer amount of reward kind (cash counts four times) through
   gRewardFuncs. For a player also play sound 0x43B, add to the shown total and
   start the RewardDisplayTask banner, or extend a running one for the same kind. */
void RewardGive(Racer *entity, int kind, int amount) {
    int slot;
    RewardTask *task;
    if (kind == REWARD_CASH) amount *= 4;
    gRewardFuncs[kind](entity, amount);
    if (entity->flags & 2) {
        slot = RacerPlayerIndex(entity);
        SoundPlayScaledForPlayer(0x43B, 255, 1.0f, slot);
        gRewardShown[slot][kind] += amount;
        if (!gRewardShowing[slot]) {
            task = TaskCreateAfter(RewardDisplayTask, 0x2800);
            if (task != 0) {
                task->timer = 120;
                task->kind = kind;
                task->slot = slot;
                gRewardShowing[slot] = 1;
                gRewardTask[slot] = task;
            }
        } else {
            task = gRewardTask[slot];
            if (task != 0 && kind == task->kind && (int)task->timer < 60)
                task->timer = 60;
        }
    }
}

/* Nitro reward: add amount nitros, capped at 99. */
void RewardNitro(Racer *entity, int amount) {
    entity->nitroCount += amount;
    if (entity->nitroCount >= 100) entity->nitroCount = 99;
}

/* Super nitro reward: add amount nitros (capped at 99) and set racer flag 0x01000000. */
void RewardSuperNitro(Racer *entity, int amount) {
    entity->nitroCount += amount;
    if (entity->nitroCount >= 100) entity->nitroCount = 99;
    entity->flags |= 0x01000000;
}

/* Cash reward: add amount to the player's cash if entity is that player's racer. */
void RewardCash(Racer *entity, int amount) {
    int slot = RacerPlayerIndex(entity);
    if (entity == &gRacers[gPlayerRacers[slot]])
        gPlayerCash[slot] += amount;
}

/* Helmet reward: add amount * 1200 to the racer's helmet value. */
void RewardHelmet(Racer *entity, int amount) {
    entity->helmetValue += amount * 1200;
}
