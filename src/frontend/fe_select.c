/* Front-end overlay, retail object 2 (0x8030D690-0x80313C80): the
 * truck-select turntable (four trucks on platforms, the camera, the bounce
 * of the trucks on their platforms), the shared sprite blits, the screen
 * setup, the shift choice, the upgrade shop, the game-over and
 * track-select screens. */
/* module: 0x8030D690 0x80313C80 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80320878 */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_racer.h"
#include "offroad_draw.h"
#include "offroad_names.h"
#include "offroad_frontend.h"
#include "offroad_sound.h"
#include "offroad_object.h"

extern float sqrtf(float);
extern float fabsf(float);

extern s16 gContinuePlayer;
extern s32 gContinuing;
extern s32 gFrameTicks;
extern s32 gPlayerTruckPick[];
extern s32 gTruckPickMap[];
extern s32 gFeAltClock;
extern Camera *gCamera;
extern float gCameraRoadClearance[];

/* Front-end scene objects (BSS of the main code, only used here): 89
 * objects spawned by FeTurntableInit; [29..32] the truck platforms, [33..36]
 * the platform shadows (?), [57..88] the 32 lights of the turntable. */
extern SceneObject *gFeSceneObjs[];

/* Per truck slot: bounce state (0 still, 1 free, 2 landed, timer). */
typedef struct FeBounce {
    s16 state;
    s16 timer;
} FeBounce;
extern FeBounce gFeBounce[];

extern SceneObject *gFePlatform;   /* current truck's platform */
extern SceneObject *gFePlatform2;   /* current truck's second platform object */
extern RacerBody *gFeTruckBody;     /* current truck body */
extern float gFeSlotSpeed[];        /* per truck slot: vertical speed */
extern s32 gMenuScreen;            /* front-end screen */
extern s32 gFeScreenVarA, gFeCounter, gFeScreenVarB, gFeScreenVarC;

extern u32 gFeSplashPalette, gFePanelImage, gFeSplashImage, gFeScenePalette, gFeLogoImage, gFePanelPalette, gFeSceneImage;
extern u32 gFeLogoPalette, gFePictureImage, gFeFrameImage, gFePicturePalette, gFeFramePalette;
extern float gFeSlotHeight[];        /* per truck slot */
extern SceneObject *gFeRecordScenery0, *gFeRecordStage, *gFeRecordScenery1, *gFeRecordScenery2;
extern float *gFePlacements[];       /* placements of the gFeSceneObjs objects */

/* Main-code data the front end uses. */
extern s32 gNumPlayers, gGameMode, gNewRecordRank, gDemoRacer;
extern u32 gSpriteSrcY, gSpriteQuadOffsetS;
extern s32 gCreditsTextX, gCreditsAuxX, gCreditsCountX, gCreditsTextY, gCreditsAuxY, gCreditsCountY, gCreditsTextUnused;
extern u32 gDigitPaletteBase, gDigitImageBase;
extern u32 gFeSheetPalette, gFeSheetImage;
extern SheetDesc gHudGlyphSheetDesc;
extern SheetDesc gFeSplashDesc, gFeLogoDesc, gFeFrameDesc, gFePanelDescA, gFeSheetDesc, gFePanelDescB, gFePictureDesc, gFeSceneDesc;
extern SheetDesc gFeRecordSceneDesc;
extern ObjTemplate gFeRecordTemplates[];  /* record-entry scene objects */
extern ObjTemplate gFeObjTemplates[];  /* front-end scene objects */
extern u32 gFeRecordPaletteTable[], gFeScenePaletteTable[];

extern DrawBlit gFeBlit;       /* the front end's blit record */
extern s32 gFePanelOffset;            /* vertical offset of the bottom panel */
extern s32 gFeTurntableAngle;            /* turntable angle */
extern float gFeLightSpread;          /* light ring spread, 1.0 at rest */
extern s32 D_80322C94;
extern SceneModel *D_80322B88, *D_80322CA8, *D_80322CD0, *D_80322C88;
extern s32 gFeRecordInserted;
extern s32 gFeSceneTemplates[89];        /* template of each scene object */
extern float gFeTruckStats[][4];     /* truck stats bars, by truck */
extern char *gFeTruckNames[];        /* truck names, by truck */
extern RacerVec3 gFeCameraEyes[];    /* camera positions of the screens */
extern s32 gTruckSlot[];          /* per player: chosen truck slot */
extern s32 gTruckChoice[];          /* per player: its truck */
extern s32 gManualShift[];
extern s32 gTextPalette;
extern u32 gTextFlags;
extern float gTextScale;
extern u32 gRaceTimeLeft;
extern u8 gCabinetLamps;
extern volatile RacerControls gPadControls[];
extern void FeNameEntryEnter(void);
extern void FeRecordTableEnter(void);
extern void FeDrawPlayerLabel(s32 x, s32 y, s32 arg2);
extern void FeQuitCheck(void);
extern void SpritePingPongStep(void);
extern void PadComboCounters(void);
extern s32 TruckSelectReadButton(void);
extern float AngleCosLerp(s32 phase);
extern void TextSetFont(s32 font);

/* An angle triple copied as one record. */
typedef struct FeAngles {
    s32 v[3];
} FeAngles;

extern float FloatRecipSafe(float value);
extern void ObjPoolInit(void);
extern SceneObject *ObjAllocClear(ObjTemplate *tmpl);
extern void ObjAddActive(SceneObject *obj);
extern void VehObjReset(RacerBody *body);
extern void ObjFreeFromList2000(SceneObject *obj);
extern void TaskEndStep(void);
extern void ContinueTask(void);
extern void AssetLoadFrontEndBankF(void);
extern void AssetLoadFrontEndBankE(void);
extern void SkyLoad(s32 sky);
extern void FeTruckBounce(s32 slot);
extern void FeTruckPlaceOnPlatform(void);
extern FeAngles gFeCameraAngles[];     /* camera angles of the screens */

/* Declarations for the shop and track-select screens. */

extern s16 gAiDifficulty;
extern s32 gQualifyStage;
extern s32 gHiddenTrackWon;
extern s32 gPlayerCash[];
extern s32 gQualifyMode;
extern s32 gFreeRaceWon;
extern s32 gDemoExitRequest;
extern s32 gModeChangeCode;
extern u32 gPadButtons[];
extern volatile u32 gPadInput[];

extern void ClockStopCountdown(void);
extern void ClockStartCountdown(void);
extern s32 TextMeasure(char *text);
extern void TextDrawMoneyCentered(s32 amount);
extern void RaceSetupEntrants(void);
extern void GameModeStartTask(void);
extern s32 RandRangeA(s32 n);
extern void MusicPlayAtMusicVolume(s32 song);
extern void LinkStubDropped(void);
extern void LinkStubTask(void);
extern void TrackStub(void);
extern void TrackStubTask(void);

/* Main-code data without names yet. */
extern s32 gFeCycle, gCircuitRace;
extern SceneObject *gFeTruckObjs[]; /* truck objects by pick */
extern char *gTrackNameTable[]; /* [0] a label, then the track names */

/* Overlay functions in the first half of this object and the next one. */
extern s32 FeShiftChoice(void);
extern void FeMainStub(void);
extern void FeShopBuy(void);
extern void FeScreensReset(void);
extern void FeClockReset(s32 a, s32 b);
extern void FeSelectTruckSlot(s32 pick);
extern void FeInputReset(void);
extern void FeTruckSwap(s32 pick, s32 flag);
extern void FeCreditsLayoutTask(void);
extern void FeContinueLayout(void);
extern s32 FeCycleStep(s32 n);

/* Overlay data (still raw). */
extern RacerVec3 gFeShopEyeKeys[];  /* camera eye keys */
extern s32 gFeShopAngleKeys[][3];     /* camera angle keys */
extern RacerVec3 gFeShopTruckKeys[];  /* truck position keys */
/* Constant tables in .rodata, defined with the first half of the object
 * (read as flat arrays: the 2-D forms change retail's loop registers). */
extern const s32 gFeTrackByRow[]; /* track by track-select row */
extern const s32 gFeTrackPicXY[]; /* track picture x, y pairs */
extern const s32 gFeTrackPicImage[]; /* track picture image index */
extern const s32 gFeTrackPicPalette[]; /* track picture palette index */
extern const s32 gFeTrackPicRect[]; /* track picture s, w, h triples */
extern const s32 gFeTrackPicAngles[]; /* track picture fly-in angles */
extern const s32 gFeShopPictureS[]; /* screen-8 sprite frames: source s */
extern const s32 gFeShopPictureRow[]; /* screen-8 sprite frames: image index */
extern s32 gFeShopSlide, gFeShopCursorPrev, gFeShopPictureSpeed;
extern s32 gFeShopCursor;
extern s32 gFeShopPictureY;
extern RacerVec3 gFeTruckPos;
extern float gFeShopItemLift;
extern s32 gFeShopHoldTicks;

void FeGameOverScreen(void);
void FeDrawPlayerLabel(s32 x, s32 y, s32 mode);
void FeQuitCheck(void);

/* ClockResetTime with the first time, or the second when gFeAltClock is
 * set. */
void FeClockReset(s32 time, s32 altTime)
{
    if (gFeAltClock != 0) {
        time = altTime;
    }
    ClockResetTime(time);
}

void FeCameraClearanceSync(void)
{
    gCameraRoadClearance[0] = gCamera->eye.y;
}

/* Select truck slot `slot`: its platform, second object and body. */
void FeSelectTruckSlot(s32 slot)
{
    gFePlatform = gFeSceneObjs[slot + 29];
    gFeTruckBody = gRacerObjs[gTruckPickMap[slot]];
    gFePlatform2 = gFeSceneObjs[slot + 33];
}

/* Bounce the current truck (slot `slot`) on its platform for this frame's
 * ticks: gravity 1.1, a spring towards the rest height, a landing sound. */
void FeTruckBounce(s32 slot)
{
    BodyWheel *wheel;
    float top;
    float d;
    float move;
    float over;
    s32 n;

    top = gFeTruckBody->dims[0] + 48.0f;
    wheel = gFeTruckBody->wheel;
    if (gMenuScreen == 1 || gMenuScreen == 3) {
        switch (gFeBounce[slot].state) {
        case 1:
            break;
        case 0:
            return;
        case 2:
            if (gFrameTicks >= gFeBounce[slot].timer) {
                gFeBounce[slot].timer = 0;
                gFeBounce[slot].state = 0;
                return;
            }
            gFeBounce[slot].timer -= gFrameTicks;
            break;
        }
    }
    for (n = 0; n < gFrameTicks; n++) {
        d = gFeSlotSpeed[slot] -= 1.1f;
        gFeTruckBody->pos.y += d;
        if (d < 0.0f) {
            gFePlatform = (SceneObject *)gFeTruckBody->slot;
            over = ((gFePlatform->pos.y - gFePlatform->model->min.y) - wheel->y) + gFeTruckBody->frontY;
            d = gFeTruckBody->pos.y - over;
            if (d <= 0.0f) {
                if (slot == gPlayerTruckPick[gContinuePlayer]) {
                    gFeSlotSpeed[slot] *= 0.98f;
                } else {
                    gFeSlotSpeed[slot] *= 0.8f;
                }
                move = d;
                over = (wheel->y - move) - top;
                if (over > 0.0f) {
                    gFeTruckBody->pos.y += over;
                    gFeSlotSpeed[slot] *= -0.25f;
                    move += over;
                    SoundPlay(0x312);
                    if (gMenuScreen == 1 || gMenuScreen == 3) {
                        gFeBounce[slot].state = 2;
                        gFeBounce[slot].timer = 80;
                    }
                }
                gFeSlotSpeed[slot] += ((wheel->y - move * 0.5f) - (gFeTruckBody->dims[0] - 12.0f)) * 0.175f;
                goto apply;
            }
        }
        move = d * 0.6f + 0.15f * 0.175f * (wheel->y - (gFeTruckBody->dims[0] - 12.0f));
        over = (wheel->y - move) - top;
        if (over > 0.0f) {
            move -= over;
        } else {
            over = (wheel->y - move) - (gFeTruckBody->dims[0] - 24.0f);
            if (over < 0.0f) {
                move += over;
            }
        }
    apply:
        wheel[0].y -= move;
        wheel[2].y -= move;
    }
    wheel[1].y = wheel[0].y;
    wheel[3].y = wheel[2].y;
    if (fabsf(gFeSlotSpeed[slot]) < 3.52f) {
        gFeSlotSpeed[slot] = 0.0f;
    }
}

/* Put the current truck body and second object on the platform's position
 * and heading, pitch the body to its axle heights, and settle its bounce. */
void FeTruckPlaceOnPlatform(void)
{
    s32 i;
    s32 j;

    gFeTruckBody->pos.x = gFePlatform->pos.x;
    gFePlatform2->pos.x = gFePlatform->pos.x;
    gFeTruckBody->chassisPos.x = gFePlatform->pos.x;
    gFeTruckBody->pos.z = gFePlatform->pos.z;
    gFePlatform2->pos.z = gFePlatform->pos.z;
    gFeTruckBody->chassisPos.z = gFePlatform->pos.z;
    gFeTruckBody->chassisPos.y = gFePlatform->pos.y - gFePlatform->model->min.y;
    gFeTruckBody->angle[1] = gFePlatform->angle[1];
    gFePlatform2->angle[1] = gFePlatform->angle[1];
    gFeTruckBody->chassisAngle[1] = gFePlatform->angle[1];
    gFeTruckBody->angle[0] = AngleAtan2Lerp((gFeTruckBody->dims[1] - gFeTruckBody->rearY) - (gFeTruckBody->dims[0] - gFeTruckBody->frontY),
                                          gFeTruckBody->frontZ - gFeTruckBody->rearZ);
    gFeTruckBody->angle[2] = 0;
    gFeTruckBody->slot = (s32)gFePlatform;
    for (i = 0; i < 10; i++) {
        if (gFeTruckBody == gRacerObjs[i]) {
            for (j = 0; j < 4; j++) {
                if (i == gTruckPickMap[j]) {
                    FeTruckBounce(j);
                    return;
                }
            }
            return;
        }
    }
}

/* Turn the camera a step (1/8) towards the current truck, offset by
 * angle[0] (pitch) and angle[1] (yaw). */
void FeCameraTrackTruck(s32 *angle)
{
    float dz;
    float dx;
    float dist;

    dz = gFeTruckBody->pos.z - gCamera->eye.z;
    dz *= dz;
    dx = gFeTruckBody->pos.x - gCamera->eye.x;
    dx *= dx;
    dx = sqrtf(dz + dx);
    dist = sqrtf(dx + dz);
    gCamera->angle[1] += ((AngleAtan2Lerp(gFeTruckBody->pos.x - gCamera->eye.x, gFeTruckBody->pos.z - gCamera->eye.z) - gCamera->angle[1]) + angle[1]) >> 3;
    gCamera->angle[0] += ((AngleAtan2Lerp(gFeTruckBody->pos.y - gCamera->eye.y, dist) - gCamera->angle[0]) + angle[0]) >> 3;
}

/* Clear the front-end input and screen state. */
void FeInputReset(void)
{
    gPadInputPressed[0] &= 0xC083;
    gFeScreenVarB = 0;
    gFeScreenVarC = 0;
    gFeScreenVarA = 0;
    gFeCounter = 0;
    gPadInputPressed[1] &= 0xC083;
}

/* Depth keys (viewDepth[0]) that keep the turntable scene drawn in order,
 * from the deepest truck platform. */
void FeSceneDepthSort(void)
{
    s32 i;
    s32 front;
    s32 a;
    s32 b;
    s32 c;
    s32 e;
    float depth;
    float d;
    float step;

    front = 0;
    depth = gFeSceneObjs[29]->viewDepth[0];
    for (i = 1; i < 4; i++) {
        d = gFeSceneObjs[29 + i]->viewDepth[0];
        if (depth < d) {
            depth = d;
            front = i;
        }
    }
    if (gMenuScreen < 2) {
        depth += 200.0f;
        for (front = 0; front < 10; front++) {
            gFeSceneObjs[11 + front]->viewDepth[0] = depth;
        }
        gFeSceneObjs[19]->viewDepth[0] = depth + 1.0f;
        for (front = 0; front < 4; front++) {
            gFeSceneObjs[33 + front]->viewDepth[0] = depth - 1.0f;
        }
        for (front = 0; front < 32; front++) {
            gFeSceneObjs[57 + front]->viewDepth[0] = depth + 2.0f;
        }
    } else if (gMenuScreen == 2) {
        if (gFeSceneObjs[48]->viewDepth[0] < gFeSceneObjs[50]->viewDepth[0]) {
            depth = gFeSceneObjs[48]->viewDepth[0];
        } else {
            depth = gFeSceneObjs[50]->viewDepth[0];
        }
        step = depth / 18.0f;
        gFeSceneObjs[11]->viewDepth[0] = depth - step;
        gFeSceneObjs[19]->viewDepth[0] = depth - step * 3.0f;
        gFeSceneObjs[33 + ((front + 1) & 3)]->viewDepth[0] = depth - step * 4.0f;
        gFeSceneObjs[29 + front]->viewDepth[0] = depth - step * 5.0f;
        gFeSceneObjs[20]->viewDepth[0] = depth - step * 6.0f;
        gFeSceneObjs[14]->viewDepth[0] = depth - step * 7.0f;
        /* one key for two objects: retail stores the same register twice */
        a = depth - step * 9.0f;
        gFeSceneObjs[16]->viewDepth[0] = a;
        gFeSceneObjs[18]->viewDepth[0] = a;
        b = depth - step * 10.0f;
        gFeSceneObjs[33 + ((front - 1) & 3)]->viewDepth[0] = b;
        gFeSceneObjs[33 + ((front + 1) & 3)]->viewDepth[0] = b;
        c = depth - step * 11.0f;
        gFeSceneObjs[29 + ((front - 1) & 3)]->viewDepth[0] = c;
        gFeSceneObjs[29 + ((front + 1) & 3)]->viewDepth[0] = c;
        e = depth - step * 12.0f;
        gFeSceneObjs[15]->viewDepth[0] = e;
        gFeSceneObjs[17]->viewDepth[0] = e;
        gFeSceneObjs[12]->viewDepth[0] = depth - step * 14.0f;
        gFeSceneObjs[33 + ((front - 2) & 3)]->viewDepth[0] = depth - step * 15.0f;
        gFeSceneObjs[29 + ((front - 2) & 3)]->viewDepth[0] = depth - step * 16.0f;
        for (front = 0; front < 32; front++) {
            gFeSceneObjs[57 + front]->viewDepth[0] = depth + 2.0f * step;
        }
    } else {
        gFeSceneObjs[12]->viewDepth[0] = gFeSceneObjs[11]->viewDepth[0] - 1;
        gFeSceneObjs[33 + gPlayerTruckPick[gContinuePlayer]]->viewDepth[0] = gFeSceneObjs[29 + gPlayerTruckPick[gContinuePlayer]]->viewDepth[0] + 1;
    }
}

/* Swap the truck in slot `slot` with its alternative (gTruckPickMap[slot]
 * and [slot + 4]), keeping its place on the platform; in two-player mode
 * player 2 cannot take a truck of player 1's group. Unless `quiet`, the new
 * truck drops in from above with sound 0x294. */
void FeTruckSwap(s32 slot, s32 quiet)
{
    RacerVec3 pos;
    FeAngles angle;
    u32 mine;
    u32 theirs;
    s32 key;
    s32 swap;

    if (gNumPlayers == 2 && gContinuePlayer == 1) {
        key = RACE_TRUCK_BYTE(&gDefaultRacerTrucks[gPlayerTruckPick[0]]);
        mine = 0;
        theirs = 0;
        AiTruckGroupMark(&mine, key);
        AiTruckGroupMark(&theirs, RACE_TRUCK_BYTE(&gDefaultRacerTrucks[slot]));
        if (mine & theirs) {
            return;
        }
    }
    if (gMenuScreen == 1 && quiet == 0) {
        gFeBounce[slot].state = 1;
        gFeBounce[slot].timer = 0;
    }
    FeSelectTruckSlot(slot);
    pos = gFeTruckBody->pos;
    angle = *(FeAngles *)gFeTruckBody->angle;
    ObjFreeFromList2000((SceneObject *)gFeTruckBody);
    swap = gTruckPickMap[slot];
    gTruckPickMap[slot] = gTruckPickMap[slot + 4];
    gTruckPickMap[slot + 4] = swap;
    FeSelectTruckSlot(slot);
    GfxWaitIdle(0);
    TruckLoadAsset(gFeTruckBody->kind);
    gFeTruckBody->pos = pos;
    *(FeAngles *)gFeTruckBody->angle = angle;
    gFeTruckBody->slot = (s32)gFeSceneObjs[slot + 29];
    gFeTruckBody->wheel[0].y = gFeTruckBody->dims[0] - 12.0f;
    gFeTruckBody->wheel[1].y = gFeTruckBody->dims[0] - 12.0f;
    gFeTruckBody->wheel[2].y = gFeTruckBody->dims[1] - 12.0f;
    gFeTruckBody->wheel[3].y = gFeTruckBody->dims[1] - 12.0f;
    gFeSlotHeight[slot] = 16.0f;
    gFeSlotSpeed[slot] = 0.0f;
    gFeTruckBody->pos.y = ((gFePlatform->pos.y - gFePlatform->model->min.y) - (gFeTruckBody->dims[0] + gFeTruckBody->dims[1]) * 0.5f)
                      + (gFeTruckBody->frontY + gFeTruckBody->rearY) * 0.5f;
    FeTruckPlaceOnPlatform();
    if (quiet == 0) {
        SoundPlay(0x294);
        gFeTruckBody->pos.y += 704.0f;
    }
    ObjAdd((SceneObject *)gFeTruckBody);
}

/* Free the turntable scene but the truck in slot `keep`, and the lights. */
void FeSceneFree(s32 keep)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != keep) {
            ObjFreeFromList2000((SceneObject *)gRacerObjs[gTruckPickMap[i]]);
            ObjFree(gFeSceneObjs[29 + i]);
            ObjFree(gFeSceneObjs[33 + i]);
        }
    }
    for (i = 0; i < 32; i++) {
        ObjFree(gFeSceneObjs[57 + i]);
    }
    for (i = 0; i < 6; i++) {
        ObjFree(gFeSceneObjs[15 + i]);
    }
    gFeSceneObjs[12]->model = gFeSceneObjs[13]->model;
    gFeSceneObjs[12]->pos.x = 0.0f;
    gFeSceneObjs[12]->pos.z = 0.0f;
    ObjFree(gFeSceneObjs[13]);
    ObjFree(gFeSceneObjs[14]);
}

/* Move pos 1/steps of the way from `from` towards `to`. */
float FeVecLerpStep(RacerVec3 *pos, RacerVec3 *from, RacerVec3 *to, s32 steps)
{
    float dx;
    float dy;
    float dz;
    float r;

    dx = to->x - from->x;
    dy = to->y - from->y;
    dz = to->z - from->z;
    r = FloatRecipSafe(steps);
    pos->x += dx * r;
    pos->y += dy * r;
    pos->z += dz * r;
    return r;
}

/* The same for binary angles, along the shorter way round. */
s32 FeAngleLerpStep(s32 *angle, s32 *from, s32 *to, s32 steps)
{
    float dx;
    float dy;
    float dz;
    float r;

    dx = (float)to[0] - (float)from[0];
    if (dx > 2147483648.0f) {
        dx -= 4294967296.0f;
    } else if (dx < -2147483648.0f) {
        dx += 4294967296.0f;
    }
    dy = (float)to[1] - (float)from[1];
    if (dy > 2147483648.0f) {
        dy -= 4294967296.0f;
    } else if (dy < -2147483648.0f) {
        dy += 4294967296.0f;
    }
    dz = (float)to[2] - (float)from[2];
    if (dz > 2147483648.0f) {
        dz -= 4294967296.0f;
    } else if (dz < -2147483648.0f) {
        dz += 4294967296.0f;
    }
    r = FloatRecipSafe(steps);
    angle[0] += (s32)(dx * r);
    angle[1] += (s32)(dy * r);
    angle[2] += (s32)(dz * r);
    return r;
}

/* Credits text layout for the front end, then the end-of-step task. */
void FeCreditsLayoutTask(void)
{
    gCreditsTextX = 290;
    gCreditsTextY = 4;
    gCreditsAuxX = 420;
    gCreditsCountX = 370;
    gCreditsAuxY = 4;
    gCreditsCountY = 14;
    gCreditsTextUnused = 4;
    TaskCreate(TaskEndStep, 0xC100);
}

void FeContinueLayout(void)
{
    gCreditsTextX = 366;
    gCreditsTextY = 44;
    gCreditsTextUnused = 4;
    TaskCreate(ContinueTask, 0xC100);
}

/* The record-entry scene: the demo racer's truck and four sky objects
 * around it. The last two blocks set gFeRecordScenery0's height again rather than
 * their own object's (as retail does). */
void FeRecordSceneInit(void)
{
    u32 image;
    u32 palette;
    s32 y;
    SceneObject *obj;
    SceneObject *obj2;
    SceneObject *obj3;

    palette = AssetDescUnpack(&gFeRecordSceneDesc, &image);
    ObjPoolInit();
    gFeTruckBody = gRacerObjs[gDemoRacer];
    ObjAddActive((SceneObject *)gFeTruckBody);
    VehObjReset(gFeTruckBody);
    y = (gFeTruckBody->pos.y + gFeTruckBody->wheel[0].y) - (gFeTruckBody->frontY + gFeTruckBody->rearY) / 2.0f;
    gFeRecordStage = ObjAllocClear(&gFeRecordTemplates[0]);
    gFeRecordStage->paletteBase = palette;
    gFeRecordStage->paletteTable = (s32)gFeRecordPaletteTable;
    gFeRecordStage->tag = 0;
    gFeRecordStage->imageBase = image;
    ObjAddActive(gFeRecordStage);
    gFeRecordStage->pos.x = gFeTruckBody->pos.x;
    gFeRecordStage->pos.y = y;
    gFeRecordStage->pos.z = gFeTruckBody->pos.z + 16.0f;
    gFeRecordStage->angle[0] = 0x80000000;
    gFeRecordStage->angle[1] = 0x80000000;
    gFeRecordStage->angle[2] = 0;
    gFeTruckBody->chassisPos.y = gFeRecordStage->pos.y;
    obj = ObjAllocClear(&gFeRecordTemplates[1]);
    obj->paletteBase = gFeRecordStage->paletteBase;
    obj->imageBase = gFeRecordStage->imageBase;
    gFeRecordScenery0 = obj;
    obj->paletteTable = gFeRecordStage->paletteTable;
    obj->tag = 0;
    ObjAddActive(obj);
    gFeRecordScenery0->pos.x = gFeTruckBody->pos.x + 576.0f;
    gFeRecordScenery0->pos.y = y + 256;
    gFeRecordScenery0->pos.z = gFeTruckBody->pos.z + 384.0f;
    gFeRecordScenery0->angle[0] = 0x80000000;
    gFeRecordScenery0->angle[1] = 0x80000000;
    gFeRecordScenery0->angle[2] = 0;
    obj2 = ObjAllocClear(&gFeRecordTemplates[1]);
    obj2->paletteBase = gFeRecordScenery0->paletteBase;
    obj2->imageBase = gFeRecordScenery0->imageBase;
    gFeRecordScenery1 = obj2;
    obj2->paletteTable = gFeRecordScenery0->paletteTable;
    obj2->tag = 0;
    ObjAddActive(obj2);
    gFeRecordScenery1->pos.x = gFeTruckBody->pos.x - 544.0f;
    gFeRecordScenery0->pos.y = y + 480;
    gFeRecordScenery1->pos.z = gFeTruckBody->pos.z + 640.0f;
    gFeRecordScenery1->angle[0] = 0x80000000;
    gFeRecordScenery1->angle[1] = 0x80000000;
    gFeRecordScenery1->angle[2] = 0;
    obj3 = ObjAllocClear(&gFeRecordTemplates[1]);
    obj3->paletteBase = gFeRecordScenery0->paletteBase;
    obj3->imageBase = gFeRecordScenery0->imageBase;
    gFeRecordScenery2 = obj3;
    obj3->paletteTable = gFeRecordScenery0->paletteTable;
    obj3->tag = 0;
    ObjAddActive(obj3);
    gFeRecordScenery2->pos.x = gFeTruckBody->pos.x - 960.0f;
    gFeRecordScenery0->pos.y = y;
    gFeRecordScenery2->pos.z = gFeTruckBody->pos.z - 960.0f;
    gFeRecordScenery2->angle[0] = 0x80000000;
    gFeRecordScenery2->angle[1] = 0x80000000;
    gFeRecordScenery2->angle[2] = 0;
}

/* Spawn front-end object `index` from template `tmpl` at its placement
 * (gFePlacements[index]: x, y, z and three angles in radians). */
void FeSceneObjSpawn(s32 tmpl, s32 index)
{
    gFeSceneObjs[index] = ObjAllocClear(&gFeObjTemplates[tmpl]);
    gFeSceneObjs[index]->paletteBase = gFeScenePalette;
    gFeSceneObjs[index]->imageBase = gFeSceneImage;
    gFeSceneObjs[index]->paletteTable = (s32)gFeScenePaletteTable;
    gFeSceneObjs[index]->tag = 0;
    gFeSceneObjs[index]->pos.x = gFePlacements[index][0];
    gFeSceneObjs[index]->pos.y = gFePlacements[index][1];
    gFeSceneObjs[index]->pos.z = gFePlacements[index][2];
    gFeSceneObjs[index]->angle[0] = gFePlacements[index][3] * (-2147483648.0f / 3.1415926f);
    gFeSceneObjs[index]->angle[1] = gFePlacements[index][4] * (-2147483648.0f / 3.1415926f);
    gFeSceneObjs[index]->angle[2] = gFePlacements[index][5] * (-2147483648.0f / 3.1415926f);
}

/* Load the sheets the front-end screens of this game mode use. */
void FrontEndAssetsInit(void)
{
    gSpriteQuadOffsetS = 0;
    gSpriteSrcY = 0;
    AssetLoadFrontEndBankF();
    AssetLoadFrontEndBankE();
    switch (gGameMode) {
    case 0:
    case 2:
    case 6:
        gFeSplashPalette = AssetDescUnpack(&gFeSplashDesc, &gFeSplashImage);
        gFeLogoPalette = AssetDescUnpack(&gFeLogoDesc, &gFeLogoImage);
        gFeFramePalette = AssetDescUnpack(&gFeFrameDesc, &gFeFrameImage);
        gFePanelPalette = AssetDescUnpack(&gFePanelDescA, &gFePanelImage);
        gFePicturePalette = AssetDescUnpack(&gFePictureDesc, &gFePictureImage);
        gFeScenePalette = AssetDescUnpack(&gFeSceneDesc, &gFeSceneImage);
        SkyLoad(12);
        break;
    case 4:
        if (gNewRecordRank != -1) {
    case 7:
            gFeFramePalette = AssetDescUnpack(&gFeFrameDesc, &gFeFrameImage);
            gFeSheetPalette = AssetDescUnpack(&gFeSheetDesc, &gFeSheetImage);
            gDigitPaletteBase = AssetDescUnpack(&gHudGlyphSheetDesc, &gDigitImageBase);
            break;
        }
        gFeFramePalette = AssetDescUnpack(&gFeFrameDesc, &gFeFrameImage);
        gFePanelPalette = AssetDescUnpack(&gFePanelDescB, &gFePanelImage);
        gFePicturePalette = AssetDescUnpack(&gFePictureDesc, &gFePictureImage);
        gFeScenePalette = AssetDescUnpack(&gFeSceneDesc, &gFeSceneImage);
        SkyLoad(12);
        break;
    }
}

/* Build the truck-select turntable (or start the record-entry / name
 * screens): spawn the 89 scene objects, link the platforms, place the four
 * trucks and the camera. */
void FeTurntableInit(void)
{
    s32 i;

    gFePanelOffset = 0;
    FeInputReset();
    if (gNewRecordRank != -1 || gGameMode == 7) {
        if (gGameMode == 7 || gFeRecordInserted == 1) {
            gMenuScreen = 6;
            FeRecordTableEnter();
        } else {
            gMenuScreen = 5;
            FeNameEntryEnter();
            FeClockReset(30, 30);
        }
    } else {
        gCabinetLamps |= 0xC0;
        ObjPoolInit();
        for (i = 0; i < sizeof(gFeSceneTemplates) / sizeof(gFeSceneTemplates[0]); i++) {
            FeSceneObjSpawn(gFeSceneTemplates[i], i);
            if (i == 33 || i == 34 || i == 35 || i == 36) {
                gFeSceneObjs[i]->flags |= 0x8000;
            }
            ObjAdd(gFeSceneObjs[i]);
        }
        gFeSceneObjs[12]->slot = (s32)gFeSceneObjs[11];
        gFeSceneObjs[13]->pos.x += 65000.0f;
        gFeSceneObjs[13]->pos.z += 65000.0f;
        gFeSceneObjs[14]->slot = (s32)gFeSceneObjs[11];
        gFeSceneObjs[33]->slot = (s32)gFeSceneObjs[12];
        gFeSceneObjs[34]->slot = (s32)gFeSceneObjs[12];
        gFeSceneObjs[35]->slot = (s32)gFeSceneObjs[12];
        gFeSceneObjs[36]->slot = (s32)gFeSceneObjs[12];
        gFeSceneObjs[29]->slot = (s32)gFeSceneObjs[33];
        gFeSceneObjs[30]->slot = (s32)gFeSceneObjs[34];
        gFeSceneObjs[31]->slot = (s32)gFeSceneObjs[35];
        gFeSceneObjs[32]->slot = (s32)gFeSceneObjs[36];
        D_80322B88 = gFeSceneObjs[57]->model;
        D_80322C88 = gFeSceneObjs[65]->model;
        D_80322CA8 = gFeSceneObjs[73]->model;
        D_80322CD0 = gFeSceneObjs[81]->model;
        for (i = 0; i < 11; i++) {
            gFeSceneObjs[i]->pos.x += 32000.0f;
            gFeSceneObjs[i]->pos.z += 65000.0f;
        }
        gFeSceneObjs[9]->slot = (s32)gFeSceneObjs[12];
        gFeSceneObjs[10]->slot = (s32)gFeSceneObjs[12];
        if (gContinuing == 0) {
            for (i = 0; i < 11; i++) {
                ObjFree(gFeSceneObjs[i]);
            }
        } else {
            FeSceneFree(gTruckSlot[gContinuePlayer]);
        }
        for (i = 0; i < 4; i++) {
            gFeSlotSpeed[i] = 0.0f;
            gFeSlotHeight[i] = 0.0f;
            FeSelectTruckSlot(i);
            gFePlatform->angle[1] = (i << 30) + 0x20000000;
            gFeTruckBody->pos.y = ((gFePlatform->pos.y - gFePlatform->model->min.y) - (gFeTruckBody->dims[0] + gFeTruckBody->dims[1]) * 0.5f)
                              + (gFeTruckBody->frontY + gFeTruckBody->rearY) * 0.5f;
            FeTruckPlaceOnPlatform();
            ObjAdd((SceneObject *)gFeTruckBody);
        }
        if (gContinuing == 0) {
            gCamera->eye.x = gFeCameraEyes[0].x;
            gCamera->eye.y = gFeCameraEyes[0].y;
            gCamera->eye.z = gFeCameraEyes[0].z;
            gCamera->angle[0] = gFeCameraAngles[0].v[0];
            gCamera->angle[1] = gFeCameraAngles[0].v[1];
            gCamera->angle[2] = gFeCameraAngles[0].v[2];
            gMenuScreen = 0;
            gFeLightSpread = 1.0f;
            D_80322C94 = -1;
            gFeScreenVarC = 20;
        } else {
            gCamera->eye.x = gFeCameraEyes[2].x;
            gCamera->eye.y = gFeCameraEyes[2].y;
            gCamera->eye.z = gFeCameraEyes[2].z;
            gCamera->angle[0] = gFeCameraAngles[2].v[0];
            gCamera->angle[1] = gFeCameraAngles[2].v[1];
            gCamera->angle[2] = gFeCameraAngles[2].v[2];
            gMenuScreen = 7;
        }
    }
    SoundPlay(0x417);
}

/* Blit image rectangle r at its own size (gFeBlit). */
void FeBlitRect(FeRect *r, u32 texture, u32 palette, s32 flags)
{
    DrawBlit *b = &gFeBlit;
    b->x0 = r->x;
    b->y0 = r->y;
    b->x1 = r->x + r->w - 1;
    b->y1 = r->y;
    b->x2 = r->x + r->w - 1;
    b->y2 = r->y + r->h - 1;
    b->x3 = r->x;
    b->y3 = r->y + r->h - 1;
    b->st[0] = r->s | (r->t << 8);
    b->st[1] = (r->s + r->w - 1) | (r->t << 8);
    b->st[2] = (r->s + r->w - 1) | ((r->t + r->h - 1) << 8);
    b->st[3] = r->s | ((r->t + r->h - 1) << 8);
    b->palette = palette;
    b->texture = texture;
    b->flags = flags | 0x200;
    GfxDrawSprite(b);
}

/* The same, stretched to width x height on screen. */
void FeBlitRectScaled(FeRect *r, u32 texture, u32 palette, s32 flags, s32 width, s32 height)
{
    DrawBlit *b = &gFeBlit;
    b->x0 = r->x;
    b->y0 = r->y;
    b->x1 = r->x + width - 1;
    b->y1 = r->y;
    b->x2 = r->x + width - 1;
    b->y2 = r->y + height - 1;
    b->x3 = r->x;
    b->y3 = r->y + height - 1;
    b->st[0] = r->s | (r->t << 8);
    b->st[1] = (r->s + r->w - 1) | (r->t << 8);
    b->st[2] = (r->s + r->w - 1) | ((r->t + r->h - 1) << 8);
    b->st[3] = r->s | ((r->t + r->h - 1) << 8);
    b->palette = palette;
    b->texture = texture;
    b->flags = flags | 0x200;
    GfxDrawSprite(b);
}

/* The title of front-end screen `screen`. */
void FeDrawTitle(s32 screen)
{
    FeRect r = { 0xAE, 0x120, 0, 0, 0xA4, 0x3A };

    r.y += gFePanelOffset;
    switch (screen) {
    case 0:
    case 1:
        r.s = 0;
        FeBlitRect(&r, gFeFrameImage + 0x14B00, gFeFramePalette + 32, 0x900);
        break;
    case 2:
    case 3:
        r.s = 0;
        FeBlitRect(&r, gFeFrameImage + 0x12E00, gFeFramePalette + 64, 0x900);
        break;
    case 7:
    case 8:
    case 13:
        r.s = 0;
        FeBlitRect(&r, gFeFrameImage + 0x11100, gFeFramePalette + 96, 0x900);
        break;
    case 9:
    case 10:
        r.s = 0;
        FeBlitRect(&r, gFeFrameImage + 0xF400, gFeFramePalette + 128, 0x900);
        break;
    case 5:
    case 6:
        r.s = 0;
        FeBlitRect(&r, gFeFrameImage + 0xD700, gFeFramePalette + 160, 0x900);
        break;
    }
}

/* The front-end frame: the bottom panel (two halves), the two animated
 * flags, and the screen title. */
void FeDrawFrame(void)
{
    FeRect left = { 0, 0x120, 0, 0, 0x100, 0x66 };
    FeRect right = { 0x100, 0x120, 0xFF, 0, -0xFE, 0x66 };
    FeRect flag;

    left.y += gFePanelOffset;
    right.y += gFePanelOffset;
    FeBlitRect(&left, gFeFrameImage, gFeFramePalette, 0x100);
    FeBlitRectScaled(&right, gFeFrameImage, gFeFramePalette, 0x100, 256, 102);
    SpritePingPongStep();
    flag.x = 420;
    flag.y = gFePanelOffset + 307;
    flag.s = gSpriteQuadOffsetS;
    flag.t = gSpriteSrcY;
    flag.w = 86;
    flag.h = 82;
    FeBlitRectScaled(&flag, gFeFrameImage + 0x8500, gFeFramePalette + 192, 0x900, 64, 61);
    flag.x = 32;
    flag.y = gFePanelOffset + 307;
    flag.s = gSpriteQuadOffsetS;
    flag.t = gSpriteSrcY;
    flag.w = 86;
    flag.h = 82;
    FeBlitRectScaled(&flag, gFeFrameImage + 0x3300, gFeFramePalette + 224, 0x900, 64, 64);
    FeDrawTitle(gMenuScreen);
}

/* Screen 0: the camera flies in to the player's truck over 20 frames. */
void FeScreenIntro(void)
{
    if (gFeCounter == 2) {
        SoundPlayInOwnSlot(0x459);
    }
    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    FeVecLerpStep(&gCamera->eye, &gFeCameraEyes[0], &gFeCameraEyes[1], 20);
    FeAngleLerpStep(gCamera->angle, gFeCameraAngles[0].v, gFeCameraAngles[1].v, 20);
    FeTruckPlaceOnPlatform();
    if (gFeCounter < 19) {
        gFeCounter++;
    } else {
        FeInputReset();
        gMenuScreen = 1;
        gFeScreenVarA = 0x2000000;
        gFeTurntableAngle = 0;
        gManualShift[gContinuePlayer] = 0;
        FeClockReset(15, 10);
    }
}

/* Raise the platform of slot `slot` by 16 up to 256 above its place. */
void FePlatformRaise(s32 slot)
{
    float base;

    base = gFePlacements[29 + slot][1];
    if (gFePlatform->pos.y < base + 256.0f) {
        if (gFePlatform->pos.y == base) {
            SoundPlay(0x20D);
        }
        gFePlatform->pos.y += 16.0f;
        gFeTruckBody->pos.y += 16.0f;
        FeTruckBounce(slot);
    }
}

/* Lower it by 16 back to its place. */
void FePlatformLower(s32 slot)
{
    float y;

    y = gFePlatform->pos.y;
    if (gFePlacements[29 + slot][1] < y) {
        gFePlatform->pos.y = y - 16.0f;
        gFeTruckBody->pos.y -= 16.0f;
        FeTruckBounce(slot);
    }
}

/* The stats panel of the player's truck at height y: four bars and the
 * truck's name. */
void FeDrawStatsPanel(s32 y)
{
    FeRect r = { 0xA0, 0, 0, 0, 0xC0, 0x3C };
    s32 i;
    s32 truck;
    float *bar;

    r.y = y;
    FeBlitRect(&r, gFePanelImage + 0x4700, gFePanelPalette + 0x120, 0x900);
    truck = gDefaultRacerTrucks[gTruckPickMap[gPlayerTruckPick[gContinuePlayer]]];
    r.x += 85;
    r.y += 6;
    r.s = 216;
    r.w = 20;
    r.h = 9;
    bar = gFeTruckStats[truck];
    for (i = 0; i < 4; i++) {
        FeBlitRectScaled(&r, gFePanelImage, gFePanelPalette + 0x140, 0x100, bar[i] * 91.0f, 9);
        r.y += 12;
    }
    TextSetFont(1);
    gTextPalette = 0x60;
    gTextScale = 1.1f;
    gTextFlags |= 4;
    TextDraw(256, y + 65, gFeTruckNames[truck]);
    TextSetFont(0);
}

/* Screen 1 panel: slide the stats panel in. */
void FeScreenSelectPanel(void)
{
    if (gFeScreenVarC > 0) {
        gFeScreenVarC--;
    }
    FeDrawStatsPanel(19 - gFeScreenVarC * 4);
    FeDrawPlayerLabel(200, 358, 0);
}

/* Turn the turntable by gFeScreenVarB: place the four platforms on their
 * circle, raise the one at the front, lower the others, and turn each
 * platform to face its direction. */
void FeTurntableTurn(void)
{
    float c;
    float s;
    s32 i;
    u32 a;
    s32 cur;
    s32 target;

    gFeTurntableAngle += gFeScreenVarB;
    c = AngleCosLerp(-gFeTurntableAngle);
    s = AngleSinLerp(-gFeTurntableAngle);
    for (i = 0; i < 4; i++) {
        FeSelectTruckSlot(i);
        gFePlatform->pos.x = gFePlacements[29 + i][0] * c - gFePlacements[29 + i][2] * s;
        gFePlatform->pos.z = gFePlacements[29 + i][0] * s + gFePlacements[29 + i][2] * c;
        a = (i << 30) + gFeTurntableAngle;
        if (a + 0x20000000 <= 0x20000000) {
            if (gFeScreenVarB >= 0) {
                FePlatformRaise(i);
            } else {
                FePlatformLower(i);
            }
            gFePlatform->angle[1] += gFeScreenVarA;
        } else if (a <= 0x20000000) {
            if (gFeScreenVarB <= 0) {
                FePlatformRaise(i);
            } else {
                FePlatformLower(i);
            }
            gFePlatform->angle[1] += gFeScreenVarA;
        } else {
            target = a + 0xA0000000;
            cur = gFePlatform->angle[1];
            if (cur != target) {
                cur &= 0xFE000000;
                gFePlatform->angle[1] = cur;
                if (cur < target) {
                    gFePlatform->angle[1] = cur + 0x4000000;
                    if (target < gFePlatform->angle[1]) {
                        gFePlatform->angle[1] = target;
                    }
                } else {
                    gFePlatform->angle[1] = cur - 0x4000000;
                    if (gFePlatform->angle[1] < target) {
                        gFePlatform->angle[1] = target;
                    }
                }
            }
        }
        FeTruckPlaceOnPlatform();
    }
}

/* Screen 1: truck select. A truck button swaps the truck; the stick turns
 * the turntable after a short hold; A or the time running out picks the
 * truck at the front. */
void FeScreenTruckSelect(void)
{
    float stick;
    s32 pick;

    stick = gPadControls[gContinuePlayer].steer;
    if (gNumPlayers == 1) {
        PadComboCounters();
    }
    pick = TruckSelectReadButton();
    if (pick >= 0) {
        FeTruckSwap(pick, 0);
        return;
    }
    if (!(gFeTurntableAngle & 0x3FFFFFFF)) {
        gPlayerTruckPick[gContinuePlayer] = -gFeTurntableAngle / 0x40000000;
        if (gPlayerTruckPick[gContinuePlayer] < 0) {
            gPlayerTruckPick[gContinuePlayer] += 4;
        }
        if (gRaceTimeLeft != 0 && (stick < -0.3f || stick > 0.3f)) {
            if (gFeCounter != 0) {
                gFeCounter++;
            } else {
                gFeCounter = 10;
            }
        } else {
            gFeCounter = 0;
            gFeScreenVarB = 0;
            goto turn;
        }
    } else {
        gFeCounter = 10;
    }
    if (gFeCounter < 10) {
        return;
    }
    if (stick < -0.3f || stick > 0.3f) {
        gFeScreenVarB = (stick < -0.3f) ? -0x2000000 : 0x2000000;
        gFeScreenVarA = -gFeScreenVarB;
    }
turn:
    FeTurntableTurn();
    if (((gPadInputPressed[gContinuePlayer] & 0x20) || gRaceTimeLeft == 0) && gFeScreenVarB == 0) {
        gRaceTimeLeft = 0;
        gMenuScreen = 2;
        FeInputReset();
        SoundPlayInOwnSlot(0x45C);
        SoundPlay(0x1FB);
        gTruckSlot[gContinuePlayer] = gPlayerTruckPick[gContinuePlayer];
        gTruckChoice[gContinuePlayer] = gTruckPickMap[gPlayerTruckPick[gContinuePlayer]];
        SoundPlayInOwnSlot(0x45C);
    }
    FeQuitCheck();
}

/* Place the 32 turntable lights between each platform's centre and their
 * own places, by the factor gFeLightSpread. */
void FeLightsPlace(void)
{
    s32 i;
    s32 j;
    float x;
    float z;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) {
            x = gFePlacements[57 + i * 8 + j][0] - gFePlacements[29 + i][0];
            z = gFePlacements[57 + i * 8 + j][2] - gFePlacements[29 + i][2];
            gFeSceneObjs[57 + i * 8 + j]->pos.x = x * gFeLightSpread + gFePlacements[29 + i][0];
            gFeSceneObjs[57 + i * 8 + j]->pos.z = z * gFeLightSpread + gFePlacements[29 + i][2];
        }
    }
}

/* Screen 2: the other trucks sink away, the lights pull in and out, the
 * camera moves to the shift choice; then screen 3. */
void FeScreenToShift(void)
{
    s32 i;

    if (gFeCounter >= 8 && gFeCounter < 20) {
        for (i = 0; i < 4; i++) {
            if (i != gPlayerTruckPick[gContinuePlayer]) {
                FeSelectTruckSlot(i);
                gFePlatform->pos.y -= 64.0f;
                gFeTruckBody->pos.y -= 64.0f;
                gFePlatform2->pos.y -= 64.0f;
                FeTruckPlaceOnPlatform();
            }
        }
    }
    if (gFeCounter < 8 || gFeCounter >= 16) {
        if (gFeCounter >= 16) {
            gFeLightSpread -= 0.24f;
        } else {
            gFeLightSpread += 0.24f;
        }
        FeLightsPlace();
    }
    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    FeVecLerpStep(&gCamera->eye, &gFeCameraEyes[1], &gFeCameraEyes[2], 24);
    FeAngleLerpStep(gCamera->angle, gFeCameraAngles[1].v, gFeCameraAngles[2].v, 24);
    gFePlatform->angle[1] += 0xFF000000;
    FeTruckPlaceOnPlatform();
    if (gFeCounter == 23) {
        FeSceneFree(gPlayerTruckPick[gContinuePlayer]);
        FeInputReset();
        gMenuScreen = 3;
        FeClockReset(10, 8);
    }
    gFeCounter++;
}

/* Screen 3: the automatic / manual shift choice (two signs sliding in on
 * screen 2). */
void FeScreenShiftDraw(void)
{
    FeRect a = { -0x16B, 0x21, 0, 0, 0xE8, 0x60 };
    FeRect b = { 0x288, 0x21, 0, 0, 0xE8, 0x60 };
    u32 textureA;
    u32 textureB;
    u32 paletteA;
    u32 paletteB;

    if (gMenuScreen == 2) {
        FeDrawStatsPanel(4 - gFeCounter * 4);
        a.x += gFeCounter * 16;
        b.x -= gFeCounter * 16;
    } else {
        a.x = 21;
        b.x = 264;
    }
    if (gManualShift[gContinuePlayer] == 0) {
        textureA = gFePictureImage + 0x12000;
        textureB = gFePictureImage;
        paletteA = gFePicturePalette + 0x400;
        paletteB = gFePicturePalette + 0x800;
    } else {
        textureA = gFePictureImage + 0x6000;
        textureB = gFePictureImage + 0xC000;
        paletteA = gFePicturePalette + 0x600;
        paletteB = gFePicturePalette + 0x400;
    }
    FeBlitRect(&a, textureA, paletteA, 0x4900);
    FeBlitRect(&b, textureB, paletteB, 0x4900);
    FeDrawPlayerLabel(200, 358, 0);
}

/* Shift choice: turn the truck; once FeShiftChoice confirms, wait ten
 * frames and for both shift voice clips (0x45F, 0x462) to end, keep the
 * truck's position in gFeTruckPos, then give player 2 his turn from screen
 * 0 (two players) or go on to screen 4. */
void FeShiftChoiceUpdate(void)
{
    s32 slot;
    s32 i;

    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    gFePlatform2->angle[1] = gFePlatform->angle[1] += -0x1000000;
    gFeTruckBody->angle[1] = gFePlatform->angle[1];
    gFeTruckBody->chassisAngle[1] = gFePlatform->angle[1];
    if (gFeScreenVarB == 0) {
        gFeScreenVarB = FeShiftChoice();
        gFeScreenVarC = 10;
    } else {
        if (gFeScreenVarC > 0) {
            gFeScreenVarC--;
        }
        if (gFeScreenVarC == 0) {
            slot = SoundFindSlot(0x45F);
            if (slot == -1 && SoundFindSlot(0x462) == slot) {
                gMenuScreen++;
                FeInputReset();
                gFeTruckPos.x = gFeTruckObjs[gPlayerTruckPick[gContinuePlayer]]->pos.x;
                gFeTruckPos.y = gFeTruckObjs[gPlayerTruckPick[gContinuePlayer]]->pos.y;
                gFeTruckPos.z = gFeTruckObjs[gPlayerTruckPick[gContinuePlayer]]->pos.z;
                if (gNumPlayers >= 2 && gContinuePlayer <= 0) {
                    gMenuScreen = 0;
                    gContinuePlayer++;
                    FeScreensReset();
                    for (i = 0; i < 4; i++) {
                        if (gTruckPickMap[i] >= 4) {
                            FeTruckSwap(i, 1);
                        }
                    }
                } else {
                    gMenuScreen = 4;
                }
            }
        }
    }
    FeQuitCheck();
    if (gNumPlayers == 1) {
        FeDrawPlayerLabel(190, 358, 1);
    }
}

/* Enter the upgrade shop: take the picked truck, put the camera and the
 * truck at their first keys, then start the shop (13) or the free-race
 * screen (15). */
void FeShopEnter(void)
{
    SceneObject *a;
    SceneObject *b;
    RacerBody *body;
    s32 pick;
    s32 player;
    float dy;

    player = gContinuePlayer;
    pick = gTruckSlot[player];
    gPlayerTruckPick[player] = pick;
    if (gTruckChoice[player] != gTruckPickMap[pick]) {
        FeTruckSwap(pick, 1);
        FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    }
    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    a = gFeSceneObjs[11];
    b = gFeSceneObjs[12];
    gCamera->eye.x = gFeShopEyeKeys[1].x;
    gCamera->eye.y = gFeShopEyeKeys[1].y;
    gCamera->eye.z = gFeShopEyeKeys[1].z;
    gCamera->angle[0] = gFeShopAngleKeys[1][0];
    gCamera->angle[1] = gFeShopAngleKeys[1][1];
    gCamera->angle[2] = gFeShopAngleKeys[1][2];
    gFePlatform->pos.x = gFeShopTruckKeys[0].x;
    gFePlatform->pos.y = gFeShopTruckKeys[0].y;
    gFePlatform->pos.z = gFeShopTruckKeys[0].z;
    gFeSlotHeight[gPlayerTruckPick[gContinuePlayer]] = 0;
    body = gFeTruckBody;
    body->pos.y = gFePlatform->pos.y - gFePlatform->model->min.y - (body->dims[0] + body->dims[1]) * 0.5f
                + (body->frontY + body->rearY) * 0.5f;
    FeTruckPlaceOnPlatform();
    dy = gFeShopEyeKeys[1].y - gFeShopEyeKeys[0].y;
    a->pos.y += dy;
    b->pos.y += dy;
    gFePlatform2->pos.y += dy;
    gFePanelOffset = 0;
    gFeTurntableAngle = gCamera->angle[1];
    a->angle[1] = gCamera->angle[1];
    b->angle[1] = gCamera->angle[1];
    FeInputReset();
    if (gFreeRaceWon == 0) {
        gContinuing = 0;
        gMenuScreen = 13;
        FeContinueLayout();
        FeClockReset(20, 20);
    } else {
        gMenuScreen = 15;
        ArcadeStubCount(0x6B);
        gFreeRaceWon = 0;
        FeClockReset(2, 2);
    }
    if (gQualifyMode == 1) {
        gContinuing = gQualifyMode;
    } else if (gMenuScreen == 13) {
        MusicPlayAtMusicVolume(9);
    }
    gFeShopCursorPrev = gFeShopCursor = 5;
    gFeScreenVarA = 1;
    gFeShopPictureY = 192;
    gFeCycle = 0;
    gFeShopPictureSpeed = 32;
    gFeShopItemLift = 0.0f;
    gFeShopSlide = 0;
    SoundPlay(0x429);
}

/* Shop screen exit check: B or the clock running out leaves; a continue
 * goes to the continue screen (8), else the game-over screen (14). */
void FeShopTimeout(void)
{
    if (gPadInputPressed[gContinuePlayer] & 0x10000) {
        gRaceTimeLeft = 0;
        gContinuing = 0;
    }
    if (gRaceTimeLeft == 0 || gRaceTimeLeft > 0x80000000 || gContinuing != 0) {
        TaskKillClass(0xC100, 0xC100);
        if (gContinuing != 0) {
            SoundStopSlot(0);
            FeInputReset();
            gFeScreenVarA = 1;
            gMenuScreen = 8;
            FeClockReset(20, 20);
            FeCreditsLayoutTask();
            SoundPlayInOwnSlot(0x489);
            MusicPlayAtMusicVolume(12);
            return;
        }
        FeInputReset();
        gGameMode = 4;
        gMenuScreen = 14;
        FeClockReset(3, 3);
        ClockStartCountdown();
    }
}

/* GAME OVER: when the clock runs out, leave the front end for the
 * attract mode (game mode 6), clearing both players' cash. */
void FeGameOverScreen(void)
{
    if (gRaceTimeLeft == 0) {
        ClockStopCountdown();
        gDemoExitRequest = 8;
        gModeChangeCode = 5;
        gGameMode = 6;
        gLinkHeaderFlags = 0;
        gMenuScreen = -1;
        gPlayerCash[0] = gPlayerCash[1] = 0;
        TaskKillClass(0xC000, 0xC000);
        if (gLinkDisabled & 2) {
            LinkStubDropped();
        }
        if (gLinkDisabled == 0) {
            TaskCreateRaw(LinkStubTask, 0x11);
        } else {
            TaskCreate(GameModeStartTask, 0xC000);
        }
        GfxFullScreenQuad();
        return;
    }
    TextSetFont(0);
    gTextFlags |= 4;
    gTextScale = 1.5f;
    TextDraw(366, 114, "GAME");
    TextDraw(366, 166, "OVER");
    TextSetFont(0);
}

/* FREE GAME: when the clock runs out, go to the continue screen (8). */
void FeFreeGameScreen(void)
{
    if (gRaceTimeLeft == 0) {
        SoundStopSlot(0);
        FeInputReset();
        gFeScreenVarA = 1;
        gMenuScreen = 8;
        FeClockReset(20, 20);
        FeCreditsLayoutTask();
        SoundPlayInOwnSlot(0x489);
        MusicPlayAtMusicVolume(12);
        return;
    }
    TextSetFont(0);
    gTextFlags |= 4;
    gTextScale = 1.5f;
    TextDraw(366, 114, "FREE");
    TextDraw(366, 166, "GAME");
    gTextFlags &= ~4;
    gTextScale = 1.0f;
}

/* Move the menu cursor gFeShopCursor up or down through count rows, wrapping,
 * with a click. The second argument is not used. */
void FeMenuCursorStep(s32 count, s32 unused)
{
    s32 old = gFeShopCursor;

    if (gPadInputPressed[gContinuePlayer] & 0x04800000) {
        gFeShopCursor = old - 1;
    } else if (gPadInputPressed[gContinuePlayer] & 0x03000000) {
        gFeShopCursor = old + 1;
    }
    if (gFeShopCursor >= count) {
        gFeShopCursor = 0;
    } else if (gFeShopCursor < 0) {
        gFeShopCursor = count - 1;
    }
    if (old != gFeShopCursor) {
        SoundPlay(0x432);
        gFeCounter++;
    }
}

/* Draw the upgrade shop: the panel sliding in from the left (gFeShopSlide),
 * five item rows with the cursor, a bar per item level, the exit row, the
 * blinking cursor frame and the player's cash. */
void FeShopDraw(void)
{
    FeRect r;
    RaceTuning *tuning;
    s32 *level;
    s32 sel;
    s32 i;
    s32 n;

    sel = gFeShopCursor;
    r.x = 0;
    r.y = 0;
    r.w = 239;
    r.h = 298;
    FeBlitRect(&r, 0, 0, 0);
    if (gMenuScreen == 13 || gMenuScreen == 14) {
        r.x = 231;
        r.y = 31;
        r.w = 512;
        r.h = 264;
        FeBlitRect(&r, 0, 0, 0x2000);
    }
    r.w = 210;
    r.s = 0;
    r.t = 0;
    r.h = 46;
    /* Written 27 - n + gFeShopSlide so that fold keeps retail's
     * (gFeShopSlide + 27) - n; here and below. */
    for (i = 0; i < 5; i++) {
        r.x = 27 - (i + 1) * 216 + gFeShopSlide;
        if (r.x > 27) {
            r.x = 27;
        }
        r.y = i * 40 + 31;
        FeBlitRectScaled(&r, gFePanelImage + 0x3000, gFePanelPalette + 0x60, 0x900, 210, 38);
    }
    r.x = 27;
    r.w = 104;
    r.h = 18;
    for (i = 0; i < 5; i++) {
        r.x = 27 - (i + 1) * 216 + gFeShopSlide;
        if (r.x > 27) {
            r.x = 27;
        }
        r.y = i * 40 + 44;
        r.x += 3;
        r.t = i * r.h;
        if (i != sel) {
            r.s = 0;
            FeBlitRectScaled(&r, gFePanelImage + 0x7600, gFePanelPalette + 0x20, 0x900, 92, 18);
        } else {
            r.s = 104;
            FeBlitRectScaled(&r, gFePanelImage + 0x7600, gFePanelPalette, 0x900, 92, 18);
        }
    }
    r.w = 0;
    r.h = 19;
    r.s = 0;
    r.t = 0;
    tuning = &gPlayerTuning[gContinuePlayer];
    for (i = 0; i < 5; i++) {
        switch (i) {
        case 0:
            level = &tuning->value[1];
            break;
        case 1:
            level = &tuning->value[3];
            break;
        case 2:
            level = &tuning->value[0];
            break;
        case 3:
            level = &tuning->value[2];
            break;
        case 4:
            level = &tuning->value[4];
            break;
        }
        if (*level > 0) {
            r.x = 134 - (i + 1) * 216 + gFeShopSlide;
            if (r.x > 134) {
                r.x = 134;
            }
            r.y = i * 40 + 43;
            r.w = *level;
            if (r.w > 10) {
                r.w = 10;
            }
            r.w = r.w * 9.7f;
            FeBlitRect(&r, gFePanelImage + 0xA300, gFePanelPalette + 0x40, 0x900);
        }
    }
    r.x = gFeShopSlide - 1271;
    if (r.x > 25) {
        r.x = 25;
    }
    r.y = 231;
    r.w = 210;
    r.h = 46;
    r.s = 0;
    r.t = 0;
    r.x += 2;
    FeBlitRect(&r, gFePanelImage + 0x1900, gFePanelPalette + 0x80, 0x900);
    gFeCounter -= gFrameTicks;
    if (gFeCounter < -20) {
        gFeCounter = 20;
    }
    if (gMenuScreen == 8 && gFeCounter >= 0) {
        r.x = gFeShopSlide - 1253;
        if (r.x > 43) {
            r.x = 43;
        }
        r.y = 243;
        r.w = 182;
        r.h = 30;
        r.s = 0;
        r.t = 0;
        r.x += 2;
        FeBlitRect(&r, gFePanelImage + 0x6500, gFePanelPalette + 0xA0, 0x900);
    }
    if (gMenuScreen == 8) {
        r.x = 23 - (sel + 1) * 216 + gFeShopSlide;
        if (r.x > 23) {
            r.x = 23;
        }
        i = (sel != 5) ? 5 : 0; /* retail reuses i's register */
        r.y = sel * 40 + 27;
        r.w = 216;
        r.h = 50;
        r.s = 0;
        r.t = 0;
        FeBlitRectScaled(&r, gFePanelImage, gFePanelPalette + 0xC0, 0x900, 216, 50 - i);
    }
    r.y = gFeShopPictureY + 43;
    if (gMenuScreen == 8 && r.y < 400) {
        n = FeCycleStep(3);
        r.x = 384;
        r.w = 128;
        r.h = 256;
        r.s = gFeShopPictureS[n];
        r.t = 0;
        FeBlitRect(&r, gFePictureImage + (gFeShopPictureRow[n] << 8), gFePicturePalette + 0x200, 0x4900);
    }
    if (gFeShopSlide < 1296) {
        gFeShopSlide += 50;
    } else {
        gFeShopSlide = 1296;
    }
    TextDrawMoneyCentered(gPlayerCash[gContinuePlayer] * 10000);
    FeDrawPlayerLabel(200, 358, 2);
}

/* Not referenced by any code. */
const char D_8032098C[] = "XXX PLACE";

/* The upgrade shop: animate the shop scenery (each item's piece slides in
 * when its row is selected), move the cursor and buy; A/Start on the exit
 * row or the clock running out leaves the shop. */
void FeShopUpdate(void)
{
    RacerVec3 r;
    RacerVec3 v;
    s32 i;
    float d; /* slide distance, then the sine (one register in retail) */
    float ax, ay, az; /* offsets of items 0, 1 and 3: separate variables, */
    float bx, by, bz; /* which local-alloc gives f20-f24 per item */
    float cx, cy, cz;
    float c;

    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    gFePlatform->angle[1] += -0x1000000;
    FeTruckPlaceOnPlatform();
    gFeShopCursorPrev = gFeShopCursor;
    FeMenuCursorStep(6, 2);
    FeShopBuy();
    gFeScreenVarC += gFeScreenVarA << 23;
    if (gFeScreenVarC > 0x17FFFFFF) {
        gFeScreenVarA = -1;
        gFeScreenVarC = 0x17800000;
    } else if (gFeScreenVarC <= (s32)0xE8000000) {
        gFeScreenVarA = 1;
        gFeScreenVarC = -0x17800000;
    }
    for (i = 0; i < 11; i++) {
        gFeSceneObjs[i]->pos.x = gFePlacements[i][0] + 32000.0f;
        gFeSceneObjs[i]->pos.y = gFePlacements[i][1] + 65000.0f;
        gFeSceneObjs[i]->slot = (s32)gFeSceneObjs[43];
        gFeSceneObjs[i]->viewDepth[0] = gFeSceneObjs[43]->viewDepth[0] - 2;
    }
    if (gFeShopCursorPrev != gFeShopCursor) {
        gFeShopItemLift = 0.0f;
        gFeShopHoldTicks = 0;
    } else if (++gFeShopHoldTicks > 10 && gFeShopItemLift < 10000.0f) {
        gFeShopItemLift += 2000.0f;
    }
    if (gFeShopCursor != 5) {
        if (gFeShopPictureSpeed < 32) {
            gFeShopPictureSpeed += 4;
        }
        gFeShopPictureY += gFeShopPictureSpeed;
        if (gFeShopPictureY > 384) {
            gFeShopPictureY = 384;
        }
    } else {
        if (gFeShopPictureY < 96 && gFeShopPictureSpeed > 4) {
            gFeShopPictureSpeed -= 4;
        }
        gFeShopPictureY -= gFeShopPictureSpeed;
        if (gFeShopPictureY < 0) {
            gFeShopPictureY = 0;
        }
    }

    /* Item 0 */
    if (gFeShopCursor != 0) {
        d = 10000.0f - gFeShopItemLift * 0.0f;
    } else {
        d = 10000.0f - gFeShopItemLift;
    }
    if (d < 10000.0f) {
        gFeSceneObjs[5]->angle[1] = (s32)(gFeScreenVarC * 0.75f) + 0xA8000000;
        gFeSceneObjs[8]->angle[2] += 0x10000000;
    } else {
        gFeSceneObjs[5]->angle[1] = 0xA8000000;
    }
    gFeSceneObjs[6]->angle[1] = gFeSceneObjs[5]->angle[1];
    gFeSceneObjs[8]->angle[1] = gFeSceneObjs[5]->angle[1];
    ax = d * 0.75f;
    gFeSceneObjs[5]->pos.x = gFePlacements[5][0] + ax;
    ay = d * 0.5f;
    gFeSceneObjs[5]->pos.y = gFePlacements[5][1] + ay;
    az = d * 0.2f;
    gFeSceneObjs[5]->pos.z = gFePlacements[5][2] + az;
    d = AngleSinLerp(-gFeSceneObjs[5]->angle[1]);
    c = AngleCosLerp(-gFeSceneObjs[5]->angle[1]);
    v.x = gFePlacements[6][0];
    v.y = gFePlacements[6][1];
    v.z = gFePlacements[6][2];
    r.x = c * v.x - d * v.z;
    r.y = v.y;
    r.z = d * v.x + c * v.z;
    gFeSceneObjs[6]->pos.x = gFePlacements[5][0] + r.x + ax;
    gFeSceneObjs[6]->pos.y = gFePlacements[5][1] + r.y + ay;
    gFeSceneObjs[6]->pos.z = gFePlacements[5][2] + r.z + az;
    gFeSceneObjs[6]->viewDepth[0] = gFeSceneObjs[5]->viewDepth[0] - 1;
    v.x = gFePlacements[8][0];
    v.y = gFePlacements[8][1];
    v.z = gFePlacements[8][2];
    r.x = c * v.x - d * v.z;
    r.y = v.y;
    r.z = d * v.x + c * v.z;
    gFeSceneObjs[8]->pos.x = gFePlacements[5][0] + r.x + ax;
    gFeSceneObjs[8]->pos.y = gFePlacements[5][1] + r.y + ay;
    gFeSceneObjs[8]->pos.z = gFePlacements[5][2] + r.z + az;
    gFeSceneObjs[8]->viewDepth[0] = gFeSceneObjs[5]->viewDepth[0] - 2;

    /* Item 1 */
    if (gFeShopCursor != 1) {
        d = 10000.0f - gFeShopItemLift * 0.0f;
    } else {
        d = 10000.0f - gFeShopItemLift;
    }
    gFeSceneObjs[3]->angle[1] = 0xDA000000;
    gFeSceneObjs[3]->angle[0] = 0xF0000000;
    bx = d * 0.75f;
    gFeSceneObjs[3]->pos.x = gFePlacements[3][0] + bx;
    by = d * 0.35000002f;
    gFeSceneObjs[3]->pos.y = gFePlacements[3][1] + by;
    bz = d * 0.2f;
    gFeSceneObjs[3]->pos.z = gFePlacements[3][2] + bz - 128.0f;
    gFeSceneObjs[2]->angle[1] = gFeSceneObjs[3]->angle[1];
    gFeSceneObjs[2]->angle[0] = 0x0E38E394;
    d = AngleSinLerp(-gFeSceneObjs[3]->angle[1]);
    c = AngleCosLerp(-gFeSceneObjs[3]->angle[1]);
    v.x = gFePlacements[2][0];
    v.y = gFePlacements[2][1];
    v.z = gFePlacements[2][2];
    r.x = c * v.x - d * v.z;
    r.y = v.y;
    r.z = d * v.x + c * v.z;
    gFeSceneObjs[2]->pos.x = gFePlacements[3][0] + r.x + bx;
    gFeSceneObjs[2]->pos.y = gFePlacements[3][1] + r.y + by - 16.0f;
    gFeSceneObjs[2]->pos.z = gFePlacements[3][2] + r.z + bz;
    gFeSceneObjs[3]->viewDepth[0] = gFeSceneObjs[2]->viewDepth[0] - 1;

    /* Item 2 */
    if (gFeShopCursor != 2) {
        d = 10000.0f - gFeShopItemLift * 0.0f;
    } else {
        d = 10000.0f - gFeShopItemLift;
    }
    gFeSceneObjs[4]->pos.x = gFePlacements[4][0] + d * 0.75f;
    gFeSceneObjs[4]->pos.y = gFePlacements[4][1] + d * 0.2f;
    gFeSceneObjs[4]->pos.z = gFePlacements[4][2] + d * 0.2f;
    gFeSceneObjs[4]->angle[1] = 0x10000000;

    /* Item 3 */
    if (gFeShopCursor != 3) {
        d = 10000.0f - gFeShopItemLift * 0.0f;
    } else {
        d = 10000.0f - gFeShopItemLift;
    }
    gFeSceneObjs[0]->angle[1] = 0x60000000;
    gFeSceneObjs[1]->angle[1] = gFeSceneObjs[0]->angle[1];
    /* fold turns this into gFeScreenVarC + (rand + 0x10000000), retail's order */
    gFeSceneObjs[1]->angle[2] = gFeScreenVarC + 0x10000000 + RandRangeA(0x2000000);
    cx = d * 0.75f;
    gFeSceneObjs[0]->pos.x = gFePlacements[0][0] + cx;
    cy = d * 0.049999997f;
    gFeSceneObjs[0]->pos.y = gFePlacements[0][1] + cy;
    cz = d * 0.2f;
    gFeSceneObjs[0]->pos.z = gFePlacements[0][2] + cz;
    d = AngleSinLerp(-gFeSceneObjs[0]->angle[1]);
    c = AngleCosLerp(-gFeSceneObjs[0]->angle[1]);
    v.x = gFePlacements[1][0];
    v.y = gFePlacements[1][1];
    v.z = gFePlacements[1][2];
    r.x = c * v.x - d * v.z;
    r.y = v.y;
    r.z = d * v.x + c * v.z;
    gFeSceneObjs[1]->pos.x = gFePlacements[0][0] + r.x + cx;
    gFeSceneObjs[1]->pos.y = gFePlacements[0][1] + r.y + cy;
    gFeSceneObjs[1]->pos.z = gFePlacements[0][2] + r.z + cz;

    /* Item 4 */
    if (gFeShopCursor != 4) {
        d = 10000.0f - gFeShopItemLift * 0.0f;
    } else {
        d = 10000.0f - gFeShopItemLift;
    }
    if (d < 10000.0f) {
        gFeSceneObjs[7]->angle[1] = gFeScreenVarC * 0.5f + 0x30000000;
        gFeSceneObjs[7]->angle[0] += 0x05B05B08;
    } else {
        gFeSceneObjs[7]->angle[1] = 0x30000000;
    }
    gFeSceneObjs[7]->pos.x = gFePlacements[7][0] + d * 0.75f;
    gFeSceneObjs[7]->pos.y = gFePlacements[7][1] + d * -0.10000001f;
    gFeSceneObjs[7]->pos.z = gFePlacements[7][2] + d * 0.2f;

    if (gFeAltClock != 0 && gRaceTimeLeft > 20) {
        gRaceTimeLeft = 20;
    }
    if (((gPadInputPressed[gContinuePlayer] & 0x24) && gFeShopCursor == 5) || gRaceTimeLeft == 0) {
        gRaceTimeLeft = 0;
        FeMainStub();
        TaskKillClass(0xC100, 0xC100);
        if (gNumPlayers >= 2 && gContinuePlayer <= 0) {
            gMenuScreen = 7;
            gContinuePlayer++;
            return;
        }
        for (i = 0; i < 11; i++) {
            ObjFree(gFeSceneObjs[i]);
        }
        if (gQualifyMode != 1) {
            SoundPlayInOwnSlot(0x453);
        }
        FeInputReset();
        gMenuScreen = 9;
        gContinuePlayer = 0;
        SoundPlay(0x417);
    }
}

/* Draw the track-select screen: the six track pictures (flying in from
 * their angles gFeTrackPicAngles while gFeScreenVarC counts to 30), the unselected
 * ones dimmed, and on screen 10 the frame round the selected one. */
void FeTrackSelectDraw(void)
{
    FeRect r;
    s32 i;
    s32 a; /* the angle, then the image index (one register in retail) */
    s32 palette;
    float dist;

    if (gQualifyMode == 1) {
        return;
    }
    if (gMenuScreen == 10) {
        r.x = 0;
        r.y = 0;
        r.w = 512;
        r.h = 298;
        FeBlitRect(&r, gFePanelImage + 0x14B00, gFePanelPalette + 0x20, 0);
    }
    dist = (30 - gFeScreenVarC) * 20;
    for (i = 0; i < 6; i++) {
        r.x = gFeTrackPicXY[i * 2];
        r.y = gFeTrackPicXY[i * 2 + 1];
        if (gMenuScreen != 10) {
            a = gFeTrackPicAngles[i];
            r.x = r.x + dist * AngleCosLerp(a);
            r.y = r.y + dist * AngleSinLerp(a);
        }
        palette = gFeTrackPicPalette[i]; /* this load order gives retail's givs */
        a = gFeTrackPicImage[i];
        r.t = 0;
        r.s = gFeTrackPicRect[i * 3];
        r.w = gFeTrackPicRect[i * 3 + 1];
        r.h = gFeTrackPicRect[i * 3 + 2];
        FeBlitRectScaled(&r, gFePictureImage + (a << 8), gFePicturePalette + palette * 2, 0x4900, 150, 126);
        if (i != gFeShopCursor) {
            r.w = 150;
            r.h = 126;
            FeBlitRect(&r, 0, 0, 0x2000);
        }
    }
    if (gMenuScreen == 10) {
        r.w = 164;
        r.h = 4;
        r.s = 0;
        r.t = 0;
        r.x = gFeTrackPicXY[gFeShopCursor * 2] + 2;
        r.y = gFeTrackPicXY[gFeShopCursor * 2 + 1] - 3;
        FeBlitRectScaled(&r, gFePanelImage + 0x7400, gFePanelPalette + 0xE0, 0x900, 148, 4);
        r.h = -2;
        r.y += 126;
        r.t += 3;
        FeBlitRectScaled(&r, gFePanelImage + 0x7400, gFePanelPalette + 0xE0, 0x900, 148, 4);
        r.h = 144;
        r.s = 236;
        r.w = 5;
        r.t = 0;
        r.y -= 122;
        FeBlitRectScaled(&r, gFePanelImage, gFePanelPalette + 0x100, 0x900, 5, 122);
        r.w = -3;
        r.x += 143;
        r.s += 4;
        FeBlitRectScaled(&r, gFePanelImage, gFePanelPalette + 0x100, 0x900, 5, 122);
    }
}

/* Leaving the shop for the track select: ease the camera and the truck
 * from key 0 to key 2 over 30 frames, then (qualifying) set up the race or
 * go to screen 10. */
void FeShopToTrackSelect(void)
{
    SceneObject *a;
    SceneObject *b;
    float y;
    float dy;

    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    y = gFePlatform->pos.y;
    a = gFeSceneObjs[11];
    b = gFeSceneObjs[12];
    if (gFeScreenVarC < 30) {
        FeVecLerpStep(&gCamera->eye, &gFeShopEyeKeys[0], &gFeShopEyeKeys[2], 30);
        FeAngleLerpStep(gCamera->angle, gFeShopAngleKeys[0], gFeShopAngleKeys[2], 30);
        FeVecLerpStep(&gFePlatform->pos, &gFeTruckPos, &gFeShopTruckKeys[1], 30);
        dy = (gFeShopEyeKeys[1].y - gFeShopEyeKeys[0].y) * 0.033333335f;
        a->pos.y += dy;
        b->pos.y += dy;
        gFePlatform2->pos.y += dy;
    }
    gFePlatform->angle[1] += -0x1000000;
    y = gFePlatform->pos.y - y;
    gFeSlotHeight[gPlayerTruckPick[gContinuePlayer]] = y;
    gFeTruckBody->pos.y += y;
    FeTruckPlaceOnPlatform();
    gFeTurntableAngle = gCamera->angle[1];
    a->angle[1] = gCamera->angle[1];
    b->angle[1] = gCamera->angle[1];
    if (gFeScreenVarC == 29) {
        FeClockReset(15, 0);
        FeInputReset();
        FeMainStub();
        if (gQualifyMode == 1) {
            gMenuScreen = 11;
            gPathDirection = gQualifyMode;
            gTrack = gCircuitRace;
            FeInputReset();
            RaceSetupEntrants();
        } else {
            SoundPlayInOwnSlot(0x453);
            gMenuScreen = 10;
        }
        gFeShopCursor = 1;
        gFeScreenVarC = 30;
        if (gFeAltClock != 0) {
            gFeScreenVarA = 20;
        } else {
            gFeScreenVarA = 0;
        }
    }
    gFeScreenVarC++;
    FeDrawPlayerLabel(190, 358, 1);
}

/* Like FeShopToTrackSelect from key 1 to key 2 over 20 frames; in qualifying it
 * also advances the stage track gCircuitRace, unlocking the bonus tracks
 * (gRaceInputActive bits 0x10000-0x40000) at stages 7-9. */
void FeQualifyNextTrack(void)
{
    float y;
    s32 limit;

    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    y = gFePlatform->pos.y;
    if (gFeScreenVarC < 20) {
        FeVecLerpStep(&gCamera->eye, &gFeShopEyeKeys[1], &gFeShopEyeKeys[2], 20);
        FeAngleLerpStep(gCamera->angle, gFeShopAngleKeys[1], gFeShopAngleKeys[2], 20);
        FeVecLerpStep(&gFePlatform->pos, &gFeShopTruckKeys[0], &gFeShopTruckKeys[1], 20);
    }
    y = gFePlatform->pos.y - y;
    gFeSlotHeight[gPlayerTruckPick[gContinuePlayer]] = y;
    gFeTruckBody->pos.y += y;
    FeTruckPlaceOnPlatform();
    if (gFeScreenVarC == 29) {
        FeClockReset(15, 0);
        FeInputReset();
        if (gQualifyMode == 1) {
            gMenuScreen = 11;
            gPathDirection = gQualifyMode;
            gHiddenTrackWon = 0;
            if (++gCircuitRace == 7 && !(gRaceInputActive & 0x10000)) {
                gHiddenTrackWon = gQualifyMode;
                gRaceInputActive |= 0x10000;
            }
            if (gCircuitRace == 8 && !(gRaceInputActive & 0x20000)) {
                gHiddenTrackWon = 2;
                gRaceInputActive |= 0x20000;
            }
            if (gCircuitRace == 9 && !(gRaceInputActive & 0x40000)) {
                gHiddenTrackWon = 3;
                gRaceInputActive |= 0x40000;
            }
            limit = 5;
            if (gAiDifficulty >= 2) {
                limit = gQualifyStage + 5;
            }
            if (gCircuitRace > limit) {
                gCircuitRace = 0;
                gQualifyStage++;
            }
            gTrack = gCircuitRace;
            FeInputReset();
            RaceSetupEntrants();
        } else {
            gMenuScreen = 10;
        }
        gFeShopCursor = 1;
        gFeScreenVarC = 30;
        if (gFeAltClock != 0) {
            gFeScreenVarA = 20;
        } else {
            gFeScreenVarA = 0;
        }
    }
    gFeScreenVarC++;
}

/* Move the track-select cursor round the 2x3 grid (rows 0-2 left, 3-5
 * right; 5 - n is the cell beside n). */
void FeTrackGridCursor(void)
{
    u32 pad;
    s32 sel;
    s32 column;

    if (gNumPlayers == 2) {
        pad = gPadInputPressed[0] | gPadInputPressed[1];
    } else {
        pad = gPadInputPressed[0];
    }
    if (pad & 0x07800000) {
        sel = gFeShopCursor;
        column = 1;
        if (sel >= 3) {
            column = 2;
        }
        if (column == 1) {
            if ((pad & 0x02000000) && sel < 3) {
                sel = 5 - sel;
            } else if (pad & 0x800000) {
                if (sel > 0) {
                    sel--;
                } else {
                    sel = 3;
                }
            } else if (pad & 0x01000000) {
                if (sel < 2) {
                    sel++;
                } else {
                    sel = 5;
                }
            }
        } else if ((pad & 0x04000000) && sel >= 3) {
            sel = 5 - sel;
        } else if (pad & 0x800000) {
            if (sel < 5) {
                sel++;
            } else {
                sel = 2;
            }
        } else if (pad & 0x01000000) {
            if (sel >= 4) {
                sel--;
            } else {
                sel = 0;
            }
        }
        if (sel != gFeShopCursor) {
            gFeShopCursor = sel;
            SoundPlay(0x432);
        }
    }
}

/* Track select: with gFeAltClock set, put the cursor on the row of gTrack;
 * else move the cursor (both of input bits 0x220000 held, once
 * gFeScreenVarA has run out, pick a random row). Button combinations unlock
 * the bonus tracks; A/Start or the timer picks gTrack (button 0x100 swaps
 * in an unlocked bonus track) and sets up the race. */
void FeTrackSelectUpdate(void)
{
    s32 i;
    s32 buttons;
    s32 pressed;
    s32 track;

    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    gFePlatform->angle[1] += -0x1000000;
    FeTruckPlaceOnPlatform();
    if (gFeAltClock != 0) {
        gRaceTimeLeft = 0;
        i = 0;
        while (gFeTrackByRow[i] != gTrack && i < 5) {
            i++;
        }        gFeShopCursor = i;
    } else {
        FeTrackGridCursor();
        if (gFeScreenVarA <= 0 && (gPadInput[0] & 0x220000) == 0x220000) {
            gRaceTimeLeft = 0;
            gFeShopCursor = RandUpTo(5);
            SoundPlay(0x432);
        }
    }
    if (gNumPlayers == 2) {
        buttons = gPadButtons[0] | gPadButtons[1];
    } else {
        buttons = gPadButtons[0];
    }
    pressed = buttons & 0xFFFF0FFF;
    if (pressed == 0x40008) {
        SoundPlay(0x429);
        gRaceInputActive |= 0x10000;
    } else if (pressed == 0x1000A) {
        SoundPlay(0x429);
        gRaceInputActive |= 0x20000;
    } else if (pressed == 0x20002) {
        SoundPlay(0x429);
        gRaceInputActive |= 0x40000;
    }
    if (gFeScreenVarA > 0) {
        gFeScreenVarA -= gFrameTicks;
    }
    if ((gPadInputPressed[0] & 0x20) || (gRaceTimeLeft == 0 && gFeScreenVarA <= 0)
        || ((gPadInputPressed[1] & 0x20) && gNumPlayers == 2)) {
        track = gFeTrackByRow[gFeShopCursor];
        gRaceTimeLeft = 0;
        gPathDirection = 1;
        gTrack = track;
        if (buttons & 0x100) {
            switch (track) {
            case 0:
                if (gRaceInputActive & 0x10000) {
                    gTrack = 6;
                }
                break;
            case 1:
                if (gRaceInputActive & 0x20000) {
                    gTrack = 7;
                }
                break;
            case 2:
                if (gRaceInputActive & 0x40000) {
                    gTrack = 8;
                }
                break;
            }
        }
        FeInputReset();
        gFeScreenVarC = 30;
        gMenuScreen++;
        RaceSetupEntrants();
    }
    FeQuitCheck();
    FeDrawPlayerLabel(190, 358, 1);
}

/* PREPARE TO RACE: ease the camera from key 2 to key 3 over 48 frames,
 * then show the track name; after 100 frames leave the front end. */
void FePrepareToRace(void)
{
    float y0;
    s32 x;

    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    y0 = gFePlatform->pos.y;
    if (gFeScreenVarA < 48) {
        FeVecLerpStep(&gCamera->eye, &gFeShopEyeKeys[2], &gFeShopEyeKeys[3], 48);
        FeAngleLerpStep(gCamera->angle, gFeShopAngleKeys[2], gFeShopAngleKeys[3], 48);
    }
    gFePlatform->angle[1] += -0x1000000;
    gFeSlotHeight[gPlayerTruckPick[gContinuePlayer]] = gFePlatform->pos.y - y0;
    gFeTruckBody->pos.y += gFeSlotHeight[gPlayerTruckPick[gContinuePlayer]];
    FeTruckPlaceOnPlatform();
    if (gFeScreenVarA >= 100) {
        gFePanelOffset = 0;
        FeInputReset();
        gContinuePlayer = 0;
        if (gLinkDisabled != 0) {
            gMenuScreen = 16;
            GfxFullScreenQuad();
        } else {
            gMenuScreen++;
        }
    } else {
        gFeScreenVarA++;
    }
    if (gFeScreenVarA >= 15) {
        if (gLinkDisabled == 0) {
            if (gFeScreenVarA == 15) {
                SoundPlayInOwnSlot(0x465);
                TrackStub();
                TaskCreateRaw(TrackStubTask, 0xC000);
            }
        } else {
            TextSetFont(0);
            gTextPalette = 0x20;
            gTextFlags |= 4;
            TextDraw(256, 20, "PREPARE TO RACE");
            gTextPalette = 0;
            gTextFlags &= ~4;
            x = TextMeasure(gTrackNameTable[gTrack + 1]);
            x -= TextMeasure(gTrackNameTable[0]);
            x >>= 1;
            x += 256;
            TextDraw(x, 52, gTrackNameTable[0]);
            gTextFlags |= 2;
            TextDraw(x, 52, gTrackNameTable[gTrack + 1]);
            gTextFlags &= ~2;
        }
    }
    if (gFeScreenVarC > 0) {
        gFeScreenVarC--;
    }
}

/* Count frames while turning the truck. */
void FeTurnTruckTick(void)
{
    gFeScreenVarA++;
    FeSelectTruckSlot(gPlayerTruckPick[gContinuePlayer]);
    gFePlatform->angle[1] += -0x1000000;
    FeTruckPlaceOnPlatform();
}

void FeSelectStub(void)
{
}

/* The player label at the foot of the screen: PLAYER 1/2 in two-player
 * games (mode 0 or 2), B-MAIN MENU in mode 1 (or mode 0 for one player). */
void FeDrawPlayerLabel(s32 x, s32 y, s32 mode)
{
    s32 palette = gTextPalette;

    TextSetFont(1);
    gTextPalette = 0x60;
    gTextScale = 1.0f;
    if ((mode == 0 || mode == 2) && gNumPlayers == 2) {
        if (gContinuePlayer == 0) {
            TextDraw(x, y + 1, "PLAYER 1");
        } else {
            TextDraw(x, y + 1, "PLAYER 2");
        }
    } else if (mode == 1 || (mode == 0 && gNumPlayers == 1)) {
        TextDraw(190, y + 1, "B-MAIN MENU");
    }
    TextSetFont(0);
    gTextPalette = palette;
}

/* B on screens 1, 3 and 10 gives up: GAME OVER at once. */
void FeQuitCheck(void)
{
    switch (gMenuScreen) {
    case 1:
        if (gPadInputPressed[gContinuePlayer] & 0x10000) {
            gRaceTimeLeft = 0;
            FeGameOverScreen();
        }
        break;
    case 3:
        if (gPadInputPressed[gContinuePlayer] & 0x10000) {
            gRaceTimeLeft = 0;
            FeGameOverScreen();
        }
        break;
    case 10:
        if ((gPadInputPressed[0] & 0x10000) || (gNumPlayers == 2 && (gPadInputPressed[1] & 0x10000))) {
            gRaceTimeLeft = 0;
            FeGameOverScreen();
        }
        break;
    }
}
