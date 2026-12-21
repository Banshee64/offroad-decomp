/* Game state, racer setup and tuning, demo race tasks (0x80030E50-0x800332DC).
 * Part of the object 0x80030E50-0x80037EA0. CreditsLayoutInit (0x800332DC)
 * stays in src/c_targets: it declares gCreditsTextFlags volatile, which
 * changes the code of the functions that follow. race_flow.c holds the rest. */
/* module: 0x80030E50 0x800332DC */
/* kmc-flags: -g */
/* kmc-rodata: 0x80087798 */
#include "offroad_scheduler_matching.h"
#include "offroad_race.h"
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_draw.h"
#include "offroad_scene.h"
#include "offroad_camera.h"
#include "offroad_racer.h"
#include "offroad_dma_matching.h"
#include "offroad_sound.h"
#include "offroad_os.h"

extern s32 gGameStateUnused, gLocalRaceStarted, gRaceEndReady;
extern s32 gRaceTimeUp, gTimeUpAll, gRaceEndedByTimeout, gTimeUpLocal;
extern s32 gPlayerTruckPick1;
extern s32 gCatchUpDisabled, gNewRecordRank, gGameStateUnused2;
extern s32 gAttractTrack, gDemoExitRequest, gContinueBonus, gPromptMsgTimer;
extern float gArcadeDifficultyFrac;
extern void RaceResetState(void), TextInit(void);
extern void TextFontAdd(s32), TextSetFont(s32);
extern u32 gGameOptionBits;
extern void AssetSelectionSave(void), CameraResetAll(void), AnimInitPool(void), ClockClear(void);
extern RacerTruckModel gTruckModels[12];
extern void VehObjPoolInit(void), TruckAssetsClear(void);
/* Reset the eight racer body objects (VehObjReset): tag = 0x2000 | (i % 4) << 16,
   kind = gDefaultRacerTrucks[i]; gTruckPickMap becomes the identity. */
extern u32 gTruckPickMap[];
extern void VehObjReset(RacerBody *);
extern RacerFunc gSavedPhysicsFuncs[], gSavedControlFns[];
extern s32 gLinkSlot, gManualShift[], gBitCount2[];
extern s16 gContinuePlayer;
extern s32 gNumHumanRacers, gHudRacerCount;
extern u32 gAiTuningBase[6];
extern void RacerTuneByDifficulty(Racer *, u32 *, float);
extern float RacerDriveRatioAddTopSpeed(Racer *, float);
extern void MarkerCreate(s32, Racer *);
extern float gDifficulty;   /* base difficulty */
extern float gTuningWeights[]; /* per-value weights */
extern u32 gTunedValues[];
extern RacerParams *gTruckStats[];
extern s32 gFrontEndSound;
extern u8 gPrimColorR, gPrimColorG, gPrimColorB;
extern s32 gObjDrawExtraPart;
extern s32 gModeChangeCode; /* write-only: set to 0/4/6/8 on game-state changes, never read */
extern s32 gLinkPlayerCount, gContinuing;
extern s32 gLinkSlotMaskInit;
extern s32 gMusicOnDefault, gEffectsOnDefault;
extern RaceTime gNewRecordTime;
extern s32 gNewRecordTruck;
extern s32 gAttractResetFlag; /* write-only: cleared on the attract-mode reset, never read */
extern float gTrackDifficulty[];
extern volatile s32 gSoundStopPending;
extern s32 gFirstBootMenu; /* 0 on the menu entry, gFirstBoot on the first boot; read by the front-end overlay */
extern s32 gFirstBoot;
extern s32 gRecordTrack;
extern void GfxPlaceListBuffers(s32);
extern void LinkStubModeBegin(void);
extern void RaceStartStub(void);
extern void CreditsLayoutInit(void);
extern void FrontEndAssetsInit(void);
extern void ObjPoolInit(void);
extern void LinkStubModeReady(void);
extern void RacerObjsResetDefault(void);
extern void LinkStubDropped(void);
extern void CameraTask(void), FrontEndStateTask(void), FrontEndResultsTask(void), FrontEndMenuTask(void);
extern u8 gFeMenuMain[], gFeMenuLegal[]; /* front-end overlay menu tables */
extern void LinkStubTask(void), CreditsPromptTask(void);
extern void CreditsStartWatchTask(void), FrontEndSplashTask(void), PlayerSlotCycleTask(void);
extern s32 gDemoRacerTrucks[];
extern SheetDesc gFxSheetDesc, gObjSheetDesc;
extern u8 gFxPaletteTable[], gObjCommonPaletteTable[];
extern s32 gObjSheetImageBases[];
extern s32 gTrackSlot1Words[];
extern s32 gIdleRpmWobbleIndex;
extern TrackDesc *gTrackDescs[];
extern s32 gCameraRacer[];
extern s32 gStartTime;
extern void SkyLoad(s32);
extern void ParticleInit(void);
extern void TrackLoad(s32);
extern void TrackObjectsInit(void);
extern void RacerInitAll(void);
extern void RacerInitDemoControls(void);
extern void RacerPlaceOnGrid(s32 *);
extern void TrackObjectsRestart(TrackDesc *, s32);
extern void RacerResetAll(void);
extern void RacerUpdateWheels(void);
extern void RacerSaveCallbacks(void);
extern void DemoRaceMusicTask(void), DemoExitTask(void);
extern void ParticleUpdateTask(void), AnimTask(void), TrackStreamTask(void), RacerPhysicsTask(void);
extern void LinkWaitTask(void), RacerControlTask(void);
extern void CameraStartDemo(void);
extern void DemoRaceWait(void);
extern void DemoRaceWaitTimer(void);
extern void ClockStartCountdown(void);
extern void RacerRestoreCallbacks(void);
extern void ClockStop(void);
extern void DemoRaceEnd(void);
extern void GameModeStartTask(void);

/* Initialize the game-state counters and retain the configured selections. */
void GameStateInit(void)
{
    s32 mode = 6;
    s32 selection0, selection1;
    s32 randomValue;
    float scale;
    gGameMode = mode;
    gAssetSelection0 = 0;
    gAssetSelection1 = 0;
    RaceResetState();
    gMinRetraces = 1;
    TextInit();
    TextFontAdd(0);
    TextFontAdd(2);
    TextSetFont(0);
    selection0 = gAssetSelectionSaved0;
    selection1 = gAssetSelectionSaved1;
    gGameStateUnused = 0;
    gRaceStarted = 0;
    gLocalRaceStarted = 0;
    gRaceEndReady = 0;
    gRaceTimeUp = 0;
    gTimeUpAll = 0;
    gRaceEndedByTimeout = 0;
    gTimeUpLocal = 0;
    gDemoRacer = 0;
    gPlayerTruckPick1 = -1;
    gPlayerTruckPick[0] = -1;
    gLinkSession = 0;
    gCatchUpDisabled = 0;
    gDemoSegment = 0;
    gNewRecordRank = -1;
    gGameStateUnused2 = 0;
    gTrack = 0;
    gAttractTrack = mode;
    gDemoExitRequest = -1;
    gAssetSelection0 = selection0;
    gAssetSelection1 = selection1;
    randomValue = ArcadeValueGet(ARCADE_DIFFICULTY);
    scale = 0.1f;
    gArcadeDifficultyFrac = (float)randomValue * scale;
    gContinueBonus = ArcadeValueGet(ARCADE_CONTINUE_CASH);
    gPromptMsgTimer = 900;
    RandSetIndex(0);
}

/* Reset per-race state: keep only the 0xC083 bits of both pads' pressed
 * words, run AssetSelectionSave, clear the cabinet lamps, cameras, animation pool
 * and clock, and reload the shifter-inverted option. */
void RaceResetState(void)
{
    gPadInputPressed[0] &= 0xC083;
    gPadInputPressed[1] &= 0xC083;
    AssetSelectionSave();
    gCabinetLamps = 0;
    CameraResetAll();
    AnimInitPool();
    ClockClear();
    gFrameTicksMax = 0;
    gShifterInverted = gGameOptionBits & 2;
}

/* Spawn one object per id (loading its shared asset once), then run the
   first four default ids. */
void RacerSpawnTruckObjs(s32 *ids, s32 count)
{
    s32 i, n;
    u32 id;
    u32 cached;
    RacerBody *object;

    for (i = 11; i >= 0; i--) gTruckModels[i].imageBase = 0;
    VehObjPoolInit();
    TruckAssetsClear();
    for (i = 0; i < count; i++) {
        id = ids[i];
        TruckLoadAsset(id);
        object = VehObjAlloc((u32 *)gTruckModels[id].bodyTemplate);
        if (!gTruckModels[id].imageBase)
            gTruckModels[id].paletteBase = AssetDescUnpack((SheetDesc *)gTruckModels[id].sheet, &gTruckModels[id].imageBase);
        object->paletteBase = gTruckModels[id].paletteBase;
        cached = gTruckModels[id].imageBase;
        object->tag = (i << 16) | 0x2000;
        object->progress = 0;
        object->kind = id;
        object->imageBase = cached;
        gRacerObjs[i] = object;
    }
    TruckAssetsClear();
    n = 4;
    if (count < 4) n = count;
    for (i = 0; i < n; i++) TruckLoadAsset(gRacerTrucks[i]);
}

void RacerObjsResetDefault(void)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        RacerBody *object = gRacerObjs[i];
        u32 mode;
        VehObjReset(object);
        mode = ((i % 4) << 16) | 0x2000;
        object->kind = gDefaultRacerTrucks[i];
        object->tag = mode;
        gTruckPickMap[i] = i;
    }
}

/* Resets every racer: clears its object state and the four lap-split slots. */
void RacerResetAll(void)
{
    s32 i;
    Racer *record;
    RacerBody *object;

    for (i = 0; i < gNumRacers; i++) {
        object = gRacerObjs[i];
        record = &gRacers[i];
        object->slot = 0;
        object->progress = 0;
        object->flags &= ~gObjFlagCameraSettled;
        record->wheel[0].groundKey = -1;
        record->wheel[0].groundObj = 0; record->wheel[0].groundTri = 0;
        record->wheel[1].groundKey = -1;
        record->wheel[1].groundObj = 0; record->wheel[1].groundTri = 0;
        record->wheel[2].groundKey = -1;
        record->wheel[2].groundObj = 0; record->wheel[2].groundTri = 0;
        record->wheel[3].groundKey = -1;
        record->wheel[3].groundObj = 0; record->wheel[3].groundTri = 0;
        record->flags = 0;
        ObjAdd((SceneObject *)object); /* truck bodies are scene objects */
    }
}

/* Saves each racer's physics and control callbacks into gSavedPhysicsFuncs/gSavedControlFns and clears them. */
void RacerSaveCallbacks(void)
{
    s32 i;
    Racer *record;
    RacerFunc saved;

    for (i = 0; i < gNumRacers; i++) {
        record = &gRacers[i];
        gSavedPhysicsFuncs[i] = record->physicsFunc;
        saved = record->controlFunc;
        record->physicsFunc = 0;
        gSavedControlFns[i] = saved;
        record->controlFunc = 0;
    }
}

/* Put back every racer's physics and control callbacks from the saved
 * copies. */
void RacerRestoreCallbacks(void)
{
    s32 i;
    Racer *racer;
    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        racer->physicsFunc = gSavedPhysicsFuncs[i];
        racer->controlFunc = gSavedControlFns[i];
    }
}

/* Return the slot whose racer record is `model` (0 if none). */
s32 RacerPlayerIndex(Racer *model)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        if (model == &gRacers[gPlayerRacers[i]]) return i;
    }
    return 0;
}

/* Copy the four fixed slot words, then map each active entrant into the slot
   table (flags 0xB0000000 | slot, 0x40000000 when selected), announce it and
   record its slot; finally set the racer counts for one or two players. */
void RaceSetupEntrants(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        gRacerTrucks[i] = gDefaultRacerTrucks[i];
        gGridEntryFlags[i] = 0;
    }
    for (i = 0; i < gNumPlayers; i++) {
        gRacerTrucks[gLinkSlot + i] = gDefaultRacerTrucks[gTruckPickMap[gPlayerTruckPick[i]]];
        gGridEntryFlags[gLinkSlot + i] = (gLinkSlot + i) | 0xB0000000;
        if (gShifterInverted) {
            if (gBitCount2[(gPadInput[gContinuePlayer] & 0x3C00) >> 10] < 3) {
                gManualShift[i] = 0;
            }
        }
        if (gManualShift[i] == 1) {
            gGridEntryFlags[gLinkSlot + i] |= 0x40000000;
        }
        ArcadeStubCount(gDefaultRacerTrucks[gTruckPickMap[gPlayerRacers[i]]] + AUDIT_TRUCK_SELECTED);
        gPlayerRacers[i] = gLinkSlot + i;
    }
    gNumHumanRacers = gNumPlayers;
    if (gNumPlayers == 2) {
        gNumRacers = 2;
        gHudRacerCount = 2;
    } else {
        gNumRacers = 8;
        gHudRacerCount = 8;
    }
}

/* Race-start setup for every racer record. In mode 3 (gGameMode) it first
   collects the best per-slot times from gPlayerTuning and counts flagged
   entries; racers then get flags and a start gap from gGridEntryFlags, and
   RacerApplyTuning or RacerTuneByDifficulty places them. limit is reused as the
   table index in the first loop (retail shares the register). */
void RacerInitAll(void)
{
    s32 i;
    s32 n;
    s32 count;
    s32 limit;
    RacerBody *obj;
    Racer *racer;
    float gap;
    float scale;

    gRacerInitMask = 0;
    for (i = 0; i < sizeof(gAiTuningBase) / sizeof(gAiTuningBase[0]); i++) {
        gAiTuningBase[i] = 0;
    }
    n = 0;
    if (gGameMode == 3) {
        gap = gReciprocals[gNumRacers - gNumHumanRacers];
        count = 0;
        for (i = 0; i < gNumRacers; i++) {
            if (gGridEntryFlags[i] & 0x80000000) {
                u32 tuning;

                limit = gGridEntryFlags[i] & 0xFFFF;
                tuning = gPlayerTuning[limit].value[i];

                if (gAiTuningBase[i] < tuning) {
                    gAiTuningBase[i] = tuning;
                }
                if (gGridEntryFlags[i] & 0x40000000) {
                    count++;
                }
            }
        }
        scale = count * gReciprocals[gNumHumanRacers];
    } else {
        gap = 0.0f;
        scale = gap;
    }
    limit = scale * (gNumRacers - gNumHumanRacers);
    for (i = 0; i < gNumRacers; i++) {
        obj = gRacerObjs[i];
        racer = &gRacers[i];
        RacerInit(racer, obj, i);
        if (gGameMode == 3) {
            if (gGridEntryFlags[i] & 0x08000000) {
                racer->flags |= 4;
            }
            if (gGridEntryFlags[i] & 0x10000000) {
                racer->flags |= 0xC0000000;
            }
            if ((s32)gGridEntryFlags[i] < 0) {
                racer->flags |= 1;
            } else if (++n >= limit) {
                racer->flags |= 0x20000000;
            }
            if (gGridEntryFlags[i] & 0x40000000) {
                racer->flags |= 0x20000000;
            }
            if (gGridEntryFlags[i] & 0x20000000) {
                racer->flags |= 2;
            }
            racer->slot = (u16)gGridEntryFlags[i];
            if (racer->flags & 1) {
                RacerApplyTuning(racer, &gPlayerTuning[racer->slot]);
            } else {
                RacerTuneByDifficulty(racer, gAiTuningBase, n * gap);
            }
            if (racer->flags & 0x20000000) {
                racer->torqueScale += 0.1f;
                racer->baseDriveRatio = racer->driveRatio = RacerDriveRatioAddTopSpeed(racer, 3.9111111f);
            }
            if (racer->flags & 0x100000) {
                racer->boost += 0.17999999f; /* 0x3E3851EB */
                racer->droopRate += 0.255f;
                racer->gripScale -= 0.24f;
            }
            if (gLinkSession != 0 && (racer->flags & 3) == 1) {
                MarkerCreate(racer->slot, racer);
            }
        }
        ObjAdd((SceneObject *)obj); /* truck bodies are scene objects */
    }
}

/* Apply a player's five tuning values to a racer: nitroCount = value 0,
   boost += v4 * 0.06, droopRate += v3 * 0.085, gripScale -= v3 * 0.04
   (floor 0.5), torqueScale += v1 * 0.015, speedBonus = v2 * 2.3466666. */
#define SCALED(v, factor) ((float)(v) * (factor))
void RacerApplyTuning(Racer *racer, RaceTuning *tuning)
{
    racer->nitroCount = tuning->value[0];
    racer->boost += SCALED(tuning->value[4], 0.06f);
    racer->droopRate += SCALED(tuning->value[3], 0.085f);
    racer->gripScale -= SCALED(tuning->value[3], 0.04f);
    racer->torqueScale += SCALED(tuning->value[1], 0.015f);
    {
        float scaled = SCALED(tuning->value[2], 2.3466666f);
        racer->speedBonus = scaled;
        if (racer->gripScale < 0.5f) racer->gripScale = 0.5f;
    }
}
#undef SCALED

/* Blend the base difficulty (gDifficulty, squared at 70%) towards its full
   value by progress^2, scale the five tuning values by it (keeping at
   least progress^2 times the caller's values) and apply them with
   RacerApplyTuning; nitroCount is raised to at least 2. */
void RacerTuneByDifficulty(Racer *racer, u32 *values, float progress)
{
    float base;
    float weighted;
    float squared;
    float blend;
    u32 *out;
    float *weights;
    u32 i;
    u32 initial;

    base = gDifficulty; weighted = base * base * 0.7f;
    squared = progress * progress;
    blend = weighted + squared * (base - weighted);
    i = 0;
    out = gTunedValues;
    weights = gTuningWeights;
    for (; i < 5; i++) {
        initial = (s32)(blend * *weights);
        *out = initial;
        if (initial < (u32)(s32)(squared * (float)*values + 0.5f)) {
            *out = (s32)(squared * (float)*values + 0.5f);
        }
        out++;
        values++;
        weights++;
    }
    RacerApplyTuning(racer, (RaceTuning *)gTunedValues);
    if (racer->nitroCount < 2) {
        racer->nitroCount = 2;
    }
}

/* Store player index's racer nitroCount as tuning value 0, then decay
   values 1-4: each loses 13% plus a random amount up to 17.8%, floored at 0. */
void RacerDecayTuning(u32 index)
{
    s32 * values;
    s32 *value;
    u32 i;
    float scale;
    float bias;
    float fraction;
    scale = 0.17776f;
    bias = 0.001f;
    i = 1;
    fraction = 0.13f;
    values = (s32 *)gPlayerTuning[index].value; /* decayed as signed words */
    values[0] = gRacers[gPlayerRacers[index]].nitroCount;
    value = values + 1;
    for (; i < 5; i++) {
        s32 amount = (s32)((float)*value * scale + bias);
        s32 random;
        s32 current, fixed, remaining;
        random = RandUpTo((u32)amount);
        current = *value;
        fixed = (s32)((float)current * fraction);
        remaining = (s32)((u32)current - ((u32)random + (u32)fixed));
        *value = remaining;
        if (remaining < 0) *value = 0;
        value++;
    }
}

/* Resets racer record `racer` (0x2F4 bytes) for truck body `body` at grid
   slot `index`: marks the slot in gRacerInitMask, sets class flags from the
   truck kind (5/7 -> 0x100000, 2/9 -> 0x200000), points racer->params at the
   kind's tuning record and places the four wheels from the body's wheel
   x offsets and axle positions, hanging at the params' mount heights.
   The field stores keep retail's order. */
void RacerInit(Racer *racer, RacerBody *body, u32 index)
{
    u32 type;
    u32 bits;

    racer->flags = 0;
    gRacerInitMask |= 1 << index;
    type = body->kind;
    bits = 1 << type;
    racer->truck = type;
    if (bits & 0xA0) racer->flags |= 0x100000;
    else if (bits & 0x204) racer->flags |= 0x200000;
    racer->index = index;
    racer->slot = 0;
    racer->body = body;
    body->progress = 0;
    body->cameraDelta = 0;
    body->viewDepth[0] = 0;
    body->viewDepth[1] = 0;
    racer->physicsFunc = 0;
    racer->controlFunc = 0;
    racer->defaultControlFunc = 0;
    racer->gear = 0;
    racer->throttle = 0;
    racer->steer = 0;
    racer->brake = 0;
    racer->controlTimer = 0;
    racer->path = 0;
    racer->prevPathPoint = 0;
    racer->pathPoint = 0;
    racer->pathBranch = 0;
    racer->aiState = 0;
    racer->wheelObj = 0;
    racer->turnAhead = 0;
    racer->lap = -1;
    racer->section = gTrackStartSection;
    racer->pathDist = gStartLineDist;
    racer->progress = gStartLineDist;
    racer->laneTarget = 0.5f;
    racer->roadPos = 0.5f;
    racer->place = gNumRacers - index - 1;
    racer->params = gTruckStats[body->kind];
    racer->prevPos.x = 0;
    racer->prevPos.y = 0;
    racer->prevPos.z = 0;
    racer->pos.x = 0;
    racer->pos.y = 0;
    racer->pos.z = 0;
    racer->vel.x = 0;
    racer->vel.y = 0;
    racer->vel.z = 0;
    racer->accel.x = 0;
    racer->accel.y = 0;
    racer->accel.z = 0;
    racer->angle[0] = 0;
    racer->angle[1] = 0;
    racer->angle[2] = 0;
    racer->angVel.x = 0;
    racer->angVel.y = 0;
    racer->angVel.z = 0;
    racer->angAccel.x = 0;
    racer->angAccel.y = 0;
    racer->angAccel.z = 0;
    racer->wheelLoad[0] = racer->params->bodyMass * -0.25f * 1.1f;
    racer->wheelLoad[1] = racer->params->bodyMass * -0.25f * 1.1f;
    racer->wheelLoad[2] = racer->params->bodyMass * -0.25f * 1.1f;
    racer->wheelLoad[3] = racer->params->bodyMass * -0.25f * 1.1f;
    racer->groundedWheels = 15;
    racer->prevGroundedWheels = 15;
    racer->twoWheelTime = 0;
    racer->wheelRpm = 0;
    racer->rpm = 0;
    racer->latAccel = 0;
    racer->longAccel = 0;
    racer->uphill = 0;
    racer->forwardSpeed = 0;
    racer->sideSpeed = 0;
    racer->speed = 0;
    racer->wheelSpeed = 0;
    racer->heading = 0;
    racer->grip[0] = 1.0f;
    racer->grip[1] = 1.0f;
    racer->airTime = 0;
    racer->edgeClearTime = 0;
    racer->edgeCorner = -1;
    racer->spinAngle = 0;
    racer->steerAngle = 0;
    racer->wheel[0].flags = 0;
    racer->wheel[0].spin = 0;
    racer->wheel[0].suspLen = 0;
    racer->wheel[0].localX = body->wheel[0].x;
    racer->wheel[0].localY = racer->params->frontMountY;
    racer->wheel[0].radius = body->frontY;
    racer->wheel[0].compression = 0;
    racer->wheel[0].worldPos.x = racer->pos.x + racer->wheel[0].localX;
    racer->wheel[0].worldPos.y = racer->pos.y;
    racer->wheel[0].worldPos.z = racer->pos.z + body->frontZ;
    racer->wheel[0].normal.x = 0;
    racer->wheel[0].normal.y = 1.0f;
    racer->wheel[0].normal.z = 0;
    racer->wheel[0].groundPoint.x = 0;
    racer->wheel[0].groundPoint.y = 0;
    racer->wheel[0].groundPoint.z = 0;
    racer->wheel[0].groundHeight = 0;
    racer->wheel[0].unk44 = 0;
    racer->wheel[0].surface = 0;
    racer->wheel[0].surfaceFlags = 0;
    racer->wheel[0].terrainFlags = 0;
    racer->wheel[0].groundObj = 0;
    racer->wheel[0].groundTri = 0;
    racer->wheel[0].cell = 0;
    racer->wheel[0].groundKey = -1;
    racer->wheel[0].missCount = 0;
    racer->wheel[1].flags = 0;
    racer->wheel[1].spin = 0;
    racer->wheel[1].suspLen = 0;
    racer->wheel[1].localX = body->wheel[1].x;
    racer->wheel[1].localY = racer->params->frontMountY;
    racer->wheel[1].radius = body->frontY;
    racer->wheel[1].compression = 0;
    racer->wheel[1].worldPos.x = racer->pos.x - racer->wheel[0].localX;
    racer->wheel[1].worldPos.y = racer->pos.y;
    racer->wheel[1].worldPos.z = racer->pos.z + body->frontZ;
    racer->wheel[1].normal.x = 0;
    racer->wheel[1].normal.y = 1.0f;
    racer->wheel[1].normal.z = 0;
    racer->wheel[1].groundPoint.x = 0;
    racer->wheel[1].groundPoint.y = 0;
    racer->wheel[1].groundPoint.z = 0;
    racer->wheel[1].groundHeight = 0;
    racer->wheel[1].unk44 = 0;
    racer->wheel[1].surface = 0;
    racer->wheel[1].surfaceFlags = 0;
    racer->wheel[1].terrainFlags = 0;
    racer->wheel[1].groundObj = 0;
    racer->wheel[1].groundTri = 0;
    racer->wheel[1].cell = 0;
    racer->wheel[1].groundKey = -1;
    racer->wheel[1].missCount = 0;
    racer->wheel[2].flags = 0;
    racer->wheel[2].spin = 0;
    racer->wheel[2].suspLen = 0;
    racer->wheel[2].localX = body->wheel[2].x;
    racer->wheel[2].localY = racer->params->rearMountY;
    racer->wheel[2].radius = body->rearY;
    racer->wheel[2].compression = 0;
    racer->wheel[2].worldPos.x = racer->pos.x + racer->wheel[0].localX;
    racer->wheel[2].worldPos.y = racer->pos.y;
    racer->wheel[2].worldPos.z = racer->pos.z - body->rearZ;
    racer->wheel[2].normal.x = 0;
    racer->wheel[2].normal.y = 1.0f;
    racer->wheel[2].normal.z = 0;
    racer->wheel[2].groundPoint.x = 0;
    racer->wheel[2].groundPoint.y = 0;
    racer->wheel[2].groundPoint.z = 0;
    racer->wheel[2].groundHeight = 0;
    racer->wheel[2].unk44 = 0;
    racer->wheel[2].surface = 0;
    racer->wheel[2].surfaceFlags = 0;
    racer->wheel[2].terrainFlags = 0;
    racer->wheel[2].groundObj = 0;
    racer->wheel[2].groundTri = 0;
    racer->wheel[2].cell = 0;
    racer->wheel[2].groundKey = -1;
    racer->wheel[2].missCount = 0;
    racer->wheel[3].flags = 0;
    racer->wheel[3].spin = 0;
    racer->wheel[3].suspLen = 0;
    racer->wheel[3].localX = body->wheel[3].x;
    racer->wheel[3].localY = racer->params->rearMountY;
    racer->wheel[3].radius = body->rearY;
    racer->wheel[3].compression = 0;
    racer->wheel[3].worldPos.x = racer->pos.x - racer->wheel[0].localX;
    racer->wheel[3].worldPos.y = racer->pos.y;
    racer->wheel[3].worldPos.z = racer->pos.z - body->rearZ;
    racer->wheel[3].normal.x = 0;
    racer->wheel[3].normal.y = 1.0f;
    racer->wheel[3].normal.z = 0;
    racer->wheel[3].groundPoint.x = 0;
    racer->wheel[3].groundPoint.y = 0;
    racer->wheel[3].groundPoint.z = 0;
    racer->wheel[3].groundHeight = 0;
    racer->wheel[3].unk44 = 0;
    racer->wheel[3].surface = 0;
    racer->wheel[3].surfaceFlags = 0;
    racer->wheel[3].terrainFlags = 0;
    racer->wheel[3].groundObj = 0;
    racer->wheel[3].groundTri = 0;
    racer->wheel[3].cell = 0;
    racer->wheel[3].groundKey = -1;
    racer->wheel[3].missCount = 0;
    racer->catchUpBoost = 0;
    racer->nitroTimer = 0;
    racer->shiftBoostTimer = 0;
    racer->helmetValue = 0;
    racer->nitroCount = 2;
    racer->droopRate = 0;
    racer->boost = 0.9f;
    racer->driveRatio = 1.0f;
    racer->torqueScale = 1.0f;
    racer->gripScale = 0.9f;
    racer->speedBonus = 0;
    racer->baseDriveRatio = racer->driveRatio;
}

/* Has any human racer (flags bit 0) passed progress threshold? In game mode
 * 1 only the first player's racer is checked. */
s32 RaceAnyPlayerPast(s32 threshold)
{
    s32 i;
    if (gGameMode == 1) {
        return threshold < gRacers[gPlayerRacers[0]].progress;
    }
    for (i = 0; i < gNumRacers; i++) {
        if ((gRacers[i].flags & 1) && threshold < gRacers[i].progress) {
            return 1;
        }
    }
    return 0;
}

/* Is any human racer's progress strictly between lower and upper (only the
   first player's racer in game mode 1)? */

s32 RaceAnyPlayerBetween(s32 lower, s32 upper)
{
    s32 i;
    s32 value;
    s32 progress;
    if (gGameMode == 1) {
        progress = gRacers[gPlayerRacers[0]].progress;
        value = 0;
        if (lower < progress) value = progress < upper;
        return value;
    }
    for (i = 0; i < gNumRacers; i++) {
        if (gRacers[i].flags & 1) {
            value = gRacers[i].progress;
            if (lower < value) {
                if (value < upper) return 1;
            }
        }
    }
    return 0;
}

/* Reports whether the given player (single-player mode) or any active racer
   has reached the threshold section. */
s32 RaceAnyPlayerAtSector(s32 threshold)
{
    s32 i;
    s32 limit;

    if (gGameMode == 1) {
        return gRacers[gPlayerRacers[0]].section >= threshold;
    }
    i = 0;
    if (i < gNumRacers) {
        limit = gNumRacers;
        do {
            if ((gRacers[i].flags & 1) && gRacers[i].section >= threshold) {
                return 1;
            }
            i++;
        } while (i < limit);
    }
    return 0;
}

/* Is the last-placed racer's section beyond threshold? */
s32 RaceLastPlaceBeyond(s32 threshold)
{
    return threshold < gRacersByPlace[gNumRacers - 1]->section;
}

/* Front-end/game-mode start task: resets display state, then starts the
   tasks for the game state in gGameMode (0 race, 2 attract, 4 results,
   6 return to menu, 7 time trial) and ends itself. */
void GameModeStartTask(void)
{
    FrontEndMenuCtx *task;

    GfxPlaceListBuffers(9);
    gPrimColorR = 255;
    gPrimColorG = 255;
    gPrimColorB = 255;
    if (gLinkDisabled == 0) {
        LinkStubModeBegin();
    }
    AssetLoad(5, 0);
    RaceResetState();
    gMinRetraces = 2;
    gCabinetLamps &= 0x3F;
    RaceStartStub();
    gRoadFeelLevel = 127;
    gRacerTrucks[0] = 0;
    gRacerTrucks[1] = 1;
    gRacerTrucks[2] = 2;
    gRacerTrucks[3] = 3;
    RacerSpawnTruckObjs(gDefaultRacerTrucks, 8);
    CreditsLayoutInit();
    FrontEndAssetsInit();
    ObjPoolInit();
    gObjDrawExtraPart = 1;
    gPadEnableMask = 832;
    gMusicEnabled = gFrontEndSound;
    gEffectsEnabled = gFrontEndSound;
    if (gLinkDisabled == 0) {
        LinkStubModeReady();
    }
    switch (gGameMode) {
    case 4:
        gModeChangeCode = 0;
        gLinkHeaderFlags = 0;
        gLinkPlayerCount = 1;
        gContinuing = 1;
        gCameraMode[0] = 8;
        gLinkSlotMask = gLinkSlotMaskInit;
        gMusicEnabled = gMusicOnDefault;
        gEffectsEnabled = gEffectsOnDefault;
        ((CameraViewTask *)TaskCreate(CameraTask, 0xC000))->view = 0;
        if (gNewRecordRank != -1 && gNumPlayers == 1) {
            gNewRecordTime = gFinishTime;
            gNewRecordTruck = gRacers[gPlayerRacers[0]].truck;
            TaskCreateRaw(FrontEndStateTask, 0xC000);
        } else {
            RacerObjsResetDefault();
            gGameMode = 2;
            TaskCreateRaw(FrontEndResultsTask, 0xC000);
        }
        break;
    case 6:
        SoundStopAll();
        gPromptMsgTimer = 900;
        gAttractResetFlag = 0;
        gGameMode = 0;
        gCarriedDifficulty = gTrackDifficulty[0];
        while (gSoundStopPending != 0) {
        }
        goto race; /* joins case 0 after its link check (a fall-through would run the check) */
    case 2:
        FrameCountersReset();
        if (gLinkDisabled & 2) {
            LinkStubDropped();
        }
        gModeChangeCode = 0;
        gLinkHeaderFlags = 0;
        gLinkPlayerCount = 1;
        gLinkSlotMask = gLinkSlotMaskInit;
        SoundStopSlot(0);
        gPadEnableMask = 832;
        gMusicEnabled = gMusicOnDefault;
        gEffectsEnabled = gEffectsOnDefault;
        RacerObjsResetDefault();
        gCameraMode[0] = 8;
        ((CameraViewTask *)TaskCreate(CameraTask, 0xC000))->view = 0;
        gFirstBootMenu = 0;
        task = TaskCreateRaw(FrontEndMenuTask, 0xC000);
        task->menu = gFeMenuMain;
        task->flag = 1;
        while (gSoundStopPending != 0) {
        }
        break;
    case 0:
        if (gLinkDisabled & 2) {
            LinkStubDropped();
            if (gLinkDisabled == 0) {
                TaskCreateRaw(LinkStubTask, 17);
                break;
            }
        }
    race:
        gModeChangeCode = 6;
        gLinkHeaderFlags = 0;
        if (gFirstBoot == 1) {
            gFirstBootMenu = gFirstBoot;
            task = TaskCreateRaw(FrontEndMenuTask, 0xC000);
            task->menu = gFeMenuLegal;
            task->flag = 0;
            break;
        }
        TaskCreate(CreditsPromptTask, 0xC000);
        TaskCreate(CreditsStartWatchTask, 0xC000);
        TaskCreateRaw(FrontEndSplashTask, 0xC000);
        break;
    case 7:
        gModeChangeCode = 6;
        gLinkHeaderFlags = 0;
        if (gLinkDisabled == 0) {
            TaskCreate(PlayerSlotCycleTask, 0xC000);
        }
        TaskCreate(CreditsPromptTask, 0xC000);
        TaskCreate(CreditsStartWatchTask, 0xC000);
        gCameraMode[0] = 8;
        gRecordTrack = gAttractTrack;
        ((CameraViewTask *)TaskCreate(CameraTask, 0xC000))->view = 0;
        TaskCreateRaw(FrontEndStateTask, 0xC000);
        break;
    }
    TaskSetNext(gCurrentTask->callback, -1);
}

/* Race start task: picks the course variant (cycling gAttractTrack 0..5 on a
   fresh start), resets race state, loads the course assets, places the
   camera (from the start grid on the first race, else at the demo racer's
   position), and starts the race tasks before ending itself. */
void DemoRaceStartTask(void)
{
    s32 n;

    if (gDemoSegment == 0) {
        if (++gAttractTrack >= 6) {
            gAttractTrack = 0;
        }
    }
    gPlayerTruckPick1 = 0;
    gPlayerTruckPick[0] = 0;
    gPlayerRacers[0] = gDemoRacer;
    gTrack = gAttractTrack;
    if (gLinkDisabled == 0) {
        LinkStubModeBegin();
    }
    RaceResetState();
    gCarriedDifficulty = 0;
    gMinRetraces = 2;
    gCabinetLamps &= 0x3F;
    gDifficulty = gTrackDifficulty[gTrack];
    RaceStartStub();
    gRoadFeelLevel = 127;
    gEffectsEnabled = 0;
    AssetLoad(36, 0);
    RacerSpawnTruckObjs(gDemoRacerTrucks, 8);
    if (gTrack == 5) {
        SkyLoad(RandUpToA(2) + 9);
    } else {
        SkyLoad(RandUpToA(8));
    }
    ParticleInit();
    TrackLoad(gTrack);
    GfxPlaceListBuffers(gTrack);
    gFxPaletteBase = AssetDescUnpack(&gFxSheetDesc, &gFxImageBase);
    gFxSheetData = (s32)gFxPaletteTable;
    gObjSheetPaletteBases[0] = AssetDescUnpack(&gObjSheetDesc, &gObjSheetImageBases[0]);
    gObjSheetPaletteTables[0] = (u32)gObjCommonPaletteTable;
    gObjSheetPaletteBases[1] = AssetDescUnpack(gTrackSlot1Descs[gTrack], &gObjSheetImageBases[1]);
    gObjSheetPaletteTables[1] = gTrackSlot1Words[gTrack];
    CreditsLayoutInit();
    gNumLaps = 1;
    gRaceStarted = 0;
    gLocalRaceStarted = 0;
    gRaceEndReady = 0;
    gRaceTimeUp = 0;
    gTimeUpAll = 0;
    gTimeUpLocal = 0;
    gAnnouncerEvents = 0;
    gPathDirection = 1;
    if (++gDemoSegment == 1) {
        gCamera->eye.x = gTrackStartCamPos[0];
        gCamera->eye.z = gTrackStartCamPos[1];
        TrackObjectsInit();
        gIdleRpmWobbleIndex = 0;
        gNumRacers = 8;
        RacerInitAll();
        RacerInitDemoControls();
        RacerPlaceOnGrid(gTrackStartCamPos);
    } else {
        n = gTrack;
        gCamera->eye.x = gRacers[gDemoRacer].pos.x;
        gCamera->eye.z = gRacers[gDemoRacer].pos.z;
        TrackObjectsRestart(gTrackDescs[n], gRacers[gDemoRacer].section);
        RacerResetAll();
    }
    RacerUpdateWheels();
    RacerSaveCallbacks();
    gGameMode = 1;
    gRaceWinner = 0;
    gNumFinished = 0;
    gObjDrawExtraPart = 1;
    TaskCreate(DemoRaceMusicTask, 0x8801);
    gCameraRacer[0] = gDemoRacer;
    gCameraTargets[0] = gRacerObjs[gDemoRacer];
    gCameraRacer[1] = gDemoRacer + 1;
    gCameraTargets[1] = gRacerObjs[gDemoRacer + 1];
    TaskCreate(CreditsPromptTask, 0x8801);
    TaskCreate(CreditsStartWatchTask, 0x8801);
    if (gDemoExitRequest >= 0) {
        TaskCreateRaw(DemoExitTask, 0x8801);
    }
    TaskCreate(ParticleUpdateTask, 3073);
    TaskCreateRaw(AnimTask, 0x8801);
    TaskCreateRaw(TrackStreamTask, 0x8801);
    CameraStartDemo();
    TaskCreate(RacerPhysicsTask, 0x8C00);
    if (gLinkDisabled == 0) {
        TaskCreate(LinkWaitTask, 0x8C00);
    }
    TaskCreate(RacerControlTask, 0x8C00);
    if (gLinkDisabled == 0) {
        LinkStubModeReady();
        if (gLinkDisabled == 0) {
            LinkStubSetState(7);
        }
    }
    ClockResetTime(gStartTime);
    TaskSetNext(gCurrentTask->callback, -1);
}

/* Attract-demo race task, first step: reset the frame counters, start the
 * track's music, mark the local race started (and the race too when link
 * play is off), then wait in DemoRaceWait. */
void DemoRaceMusicTask(void)
{
    FrameCountersReset();
    MusicForceTrack(gTrack);
    gLocalRaceStarted = 1;
    if (gLinkDisabled != 0) {
        gRaceStarted = 1;
    }
    TaskSetNext((u32)DemoRaceWait, 1);
}

/* Attract-demo race step: once the race has started, start the player-slot
 * cycle task (link play on), the countdown clock and the saved racer
 * callbacks, then wait in DemoRaceWaitTimer. */
void DemoRaceWait(void)
{
    if (gRaceStarted != 0) {
        if (gLinkDisabled == 0) {
            TaskCreate(PlayerSlotCycleTask, 0x8C00);
        }
        ClockStartCountdown();
        RacerRestoreCallbacks();
        TaskSetNext((u32)DemoRaceWaitTimer, 1);
        return;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}

/* Attract-demo race step: when the race clock runs out, stop it, flag time
 * up (and race end ready when link play is off) and go to DemoRaceEnd. */
void DemoRaceWaitTimer(void)
{
    if (gRaceTimeLeft != 0) {
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    ClockStop();
    gRaceTimeUp = 1;
    if (gLinkDisabled != 0) {
        gRaceEndReady = 1;
    }
    TaskSetNext((u32)DemoRaceEnd, 0);
}

/* Attract-demo race end: once the race end is ready, pick the next game mode
 * (7 unless attract mode 2; demo segment wraps after 3), stop sound, draw
 * a full-screen quad, kill the race task classes, advance gDemoRacer (0..3), restore
 * the frame function and start GameModeStartTask. Ends itself. */
void DemoRaceEnd(void)
{
    if (gRaceEndReady == 0) {
        TaskSetNext(TASK_CTX(u32)[1], 1);
        return;
    }
    if (gGameMode != 2) {
        if (gDemoSegment >= 3) {
            gDemoSegment = 0;
        }
        gGameMode = 7;
    }
    SoundStopAll();
    GfxFullScreenQuad();
    TaskKillClass(0x800, 0x800);
    TaskKillClass(0xA00, 0xA00);
    if (++gDemoRacer >= 4) {
        gDemoRacer = 0;
    }
    gFrameFunc = gFrameFuncDefault;
    TaskCreate(GameModeStartTask, 0xC000);
    TaskSetNext(TASK_CTX(u32)[1], -1);
}
