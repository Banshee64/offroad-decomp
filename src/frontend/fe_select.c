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
#include "offroad_sound.h"
#include "offroad_object.h"

extern float sqrtf(float);
extern float fabsf(float);

extern s16 gContinuePlayer;
extern s32 gContinuing;
extern s32 gFrameTicks;
extern s32 gPlayerTruckPick[];
extern s32 gTruckPickMap[];
extern s32 D_800903E8;
extern Camera *gCamera;
extern float gCameraRoadClearance[];

/* Front-end scene objects (BSS of the main code, only used here): 89
 * objects spawned by func_8030F0D0; [29..32] the truck platforms, [33..36]
 * the platform shadows (?), [57..88] the 32 lights of the turntable. */
extern SceneObject *D_80095FA0[];

/* Per truck slot: bounce state (0 still, 1 free, 2 landed, timer). */
typedef struct FeBounce {
    s16 state;
    s16 timer;
} FeBounce;
extern FeBounce D_80322B68[];

extern SceneObject *D_80322BEC;   /* current truck's platform */
extern SceneObject *D_80322C6C;   /* current truck's second platform object */
extern RacerBody *D_80322CB4;     /* current truck body */
extern float D_80322C50[];        /* per truck slot: vertical speed */
extern s32 D_80322C70;            /* front-end screen */
extern s32 D_80322B54, D_80322C10, D_80322C3C, D_80322C64;

extern u32 D_80322C28, D_80322C40, D_80322C44, D_80322C74, D_80322C80, D_80322C84, D_80322C8C;
extern u32 D_80322B58, D_80322BE0, D_80322CB0, D_80322CC0, D_80322CC4;
extern float D_80322C00[];        /* per truck slot */
extern SceneObject *D_80322CA0, *D_80322CA4, *D_80322B60, *D_80322C7C;
extern float *D_8031DDC4[];       /* placements of the D_80095FA0 objects */

/* Main-code data the front end uses. */
extern s32 gNumPlayers, gGameMode, gNewRecordRank, gDemoRacer;
extern u32 gSpriteSrcY, gSpriteQuadOffsetS;
extern s32 gCreditsTextX, gCreditsAuxX, gCreditsCountX, gCreditsTextY, gCreditsAuxY, gCreditsCountY, gCreditsTextUnused;
extern u32 gDigitPaletteBase, gDigitImageBase;
extern u32 D_8012C34C, D_8009048C;
extern SheetDesc gHudGlyphSheetDesc;
extern SheetDesc D_801C33B0, D_801FD7C0, D_802E18C0, D_801A7990, D_80227E80, D_8025A7A0, D_802CAFB0, D_802FC0A0;
extern SheetDesc D_802317D8;
extern ObjTemplate D_802372E0[];  /* record-entry scene objects */
extern ObjTemplate D_8030C8C8[];  /* front-end scene objects */
extern u32 D_80227E90[], D_802E18D0[];

/* A sprite-sheet rectangle: screen position, texel position, size. */
typedef struct FeRect {
    s32 x;
    s32 y;
    s32 s;
    s32 t;
    s32 w;
    s32 h;
} FeRect;

extern DrawBlit D_80322B90;       /* the front end's blit record */
extern s32 D_80322B5C;            /* vertical offset of the bottom panel */
extern s32 D_80322BF0;            /* turntable angle */
extern float D_80322BCC;          /* light ring spread, 1.0 at rest */
extern s32 D_80322C94;
extern SceneModel *D_80322B88, *D_80322CA8, *D_80322CD0, *D_80322C88;
extern s32 D_8031DF30;
extern s32 D_803205E8[89];        /* template of each scene object */
extern float D_8032074C[][4];     /* truck stats bars, by truck */
extern char *D_8031E734[];        /* truck names, by truck */
extern RacerVec3 D_8031E5DC[];    /* camera positions of the screens */
extern s32 D_800D531C[];          /* per player: chosen truck slot */
extern s32 D_8010232C[];          /* per player: its truck */
extern s32 gManualShift[];
extern s32 gTextPalette;
extern u32 gTextFlags;
extern float gTextScale;
extern u32 gRaceTimeLeft;
extern u8 gCabinetLamps;
extern volatile RacerControls gPadControls[];
extern void func_80314B4C(void);
extern void func_80314EE8(void);
extern void func_80313A6C(s32 x, s32 y, s32 arg2);
extern void func_80313B80(void);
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
extern void func_8030D73C(s32 slot);
extern void func_8030DB7C(void);
extern FeAngles D_8031E624[];     /* camera angles of the screens */

/* Declarations for the shop and track-select screens. */

extern s16 gContinuePlayer;
extern Camera *gCamera;
extern s16 gAiDifficulty;
extern s32 gQualifyStage;
extern s32 D_8006D9E4;
extern s32 gContinuing;
extern s32 gPlayerCash[];
extern s32 gTruckPickMap[];
extern s32 gQualifyMode;
extern s32 gFreeRaceWon;
extern s32 gDemoExitRequest;
extern s32 gModeChangeCode;
extern float gTextScale;
extern u32 gPadButtons[];
extern volatile u32 gPadInput[];

extern void ClockStopCountdown(void);
extern void ClockStartCountdown(void);
extern void TextSetFont(s32 font);
extern s32 TextMeasure(char *text);
extern void TextDrawMoneyCentered(s32 amount);
extern void RaceSetupEntrants(void);
extern void GameModeStartTask(void);
extern float AngleCosLerp(s32 phase);
extern s32 RandRangeA(s32 n);
extern void MusicPlayAtMusicVolume(s32 song);
extern void LinkStubDropped(void);
extern void LinkStubTask(void);
extern void TrackStub(void);
extern void TrackStubTask(void);

/* Main-code data without names yet. */
extern s32 D_800903C8, D_800903E8, D_80090478;
extern SceneObject *D_80095FA0[]; /* front-end scenery objects */
extern SceneObject *D_80096014[]; /* truck objects by pick */
extern s32 D_800D531C[];
extern s32 D_8010232C[];
extern char *D_80082754[]; /* [0] a label, then the track names */

/* Overlay functions in the first half of this object and the next one. */
extern s32 func_8030CDD4(void);
extern void func_8030CB2C(void);
extern void func_8030CB34(void);
extern void func_8030D5DC(void);
extern void func_8030D690(s32 a, s32 b);
extern void func_8030D6DC(s32 pick);
extern void func_8030DB7C(void);
extern void func_8030DDF8(void);
extern void func_8030E308(s32 pick, s32 flag);
extern void func_8030EA08(void);
extern void func_8030EA7C(void);
extern s32 func_803146C0(s32 n);

/* Overlay data (still raw). */
extern RacerVec3 D_8031E5F4[];  /* camera eye keys */
extern s32 D_8031E63C[][3];     /* camera angle keys */
extern RacerVec3 D_8031E678[];  /* truck position keys */
/* Constant tables in .rodata, defined with the first half of the object
 * (read as flat arrays: the 2-D forms change retail's loop registers). */
extern const s32 D_803204F8[]; /* track by track-select row */
extern const s32 D_80320510[]; /* track picture x, y pairs */
extern const s32 D_80320540[]; /* track picture image index */
extern const s32 D_80320558[]; /* track picture palette index */
extern const s32 D_80320588[]; /* track picture s, w, h triples */
extern const s32 D_803205D0[]; /* track picture fly-in angles */
extern const s32 D_80320858[]; /* screen-8 sprite frames: source s */
extern const s32 D_80320868[]; /* screen-8 sprite frames: image index */
extern s32 D_80322B54, D_80322B5C, D_80322B78, D_80322BD0, D_80322BD4;
extern s32 D_80322BE8, D_80322BF0;
extern SceneObject *D_80322BEC;
extern float D_80322C00[];
extern s32 D_80322C10, D_80322C14;
extern RacerVec3 D_80322C2C;
extern s32 D_80322C3C, D_80322C64;
extern SceneObject *D_80322C6C;
extern s32 D_80322C70;
extern float D_80322C90;
extern RacerBody *D_80322CB4;
extern s32 D_80322CBC;

void func_80311030(void);
void func_80313A6C(s32 x, s32 y, s32 mode);
void func_80313B80(void);

/* ClockResetTime with the first time, or the second when D_800903E8 is
 * set. */
void func_8030D690(s32 time, s32 altTime)
{
    if (D_800903E8 != 0) {
        time = altTime;
    }
    ClockResetTime(time);
}

void func_8030D6C0(void)
{
    gCameraRoadClearance[0] = gCamera->eye.y;
}

/* Select truck slot `slot`: its platform, second object and body. */
void func_8030D6DC(s32 slot)
{
    D_80322BEC = D_80095FA0[slot + 29];
    D_80322CB4 = gRacerObjs[gTruckPickMap[slot]];
    D_80322C6C = D_80095FA0[slot + 33];
}

/* Bounce the current truck (slot `slot`) on its platform for this frame's
 * ticks: gravity 1.1, a spring towards the rest height, a landing sound. */
void func_8030D73C(s32 slot)
{
    BodyWheel *wheel;
    float top;
    float d;
    float move;
    float over;
    s32 n;

    top = D_80322CB4->dims[0] + 48.0f;
    wheel = D_80322CB4->wheel;
    if (D_80322C70 == 1 || D_80322C70 == 3) {
        switch (D_80322B68[slot].state) {
        case 1:
            break;
        case 0:
            return;
        case 2:
            if (gFrameTicks >= D_80322B68[slot].timer) {
                D_80322B68[slot].timer = 0;
                D_80322B68[slot].state = 0;
                return;
            }
            D_80322B68[slot].timer -= gFrameTicks;
            break;
        }
    }
    for (n = 0; n < gFrameTicks; n++) {
        d = D_80322C50[slot] -= 1.1f;
        D_80322CB4->pos.y += d;
        if (d < 0.0f) {
            D_80322BEC = (SceneObject *)D_80322CB4->slot;
            over = ((D_80322BEC->pos.y - D_80322BEC->model->min.y) - wheel->y) + D_80322CB4->frontY;
            d = D_80322CB4->pos.y - over;
            if (d <= 0.0f) {
                if (slot == gPlayerTruckPick[gContinuePlayer]) {
                    D_80322C50[slot] *= 0.98f;
                } else {
                    D_80322C50[slot] *= 0.8f;
                }
                move = d;
                over = (wheel->y - move) - top;
                if (over > 0.0f) {
                    D_80322CB4->pos.y += over;
                    D_80322C50[slot] *= -0.25f;
                    move += over;
                    SoundPlay(0x312);
                    if (D_80322C70 == 1 || D_80322C70 == 3) {
                        D_80322B68[slot].state = 2;
                        D_80322B68[slot].timer = 80;
                    }
                }
                D_80322C50[slot] += ((wheel->y - move * 0.5f) - (D_80322CB4->dims[0] - 12.0f)) * 0.175f;
                goto apply;
            }
        }
        move = d * 0.6f + 0.15f * 0.175f * (wheel->y - (D_80322CB4->dims[0] - 12.0f));
        over = (wheel->y - move) - top;
        if (over > 0.0f) {
            move -= over;
        } else {
            over = (wheel->y - move) - (D_80322CB4->dims[0] - 24.0f);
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
    if (fabsf(D_80322C50[slot]) < 3.52f) {
        D_80322C50[slot] = 0.0f;
    }
}

/* Put the current truck body and second object on the platform's position
 * and heading, pitch the body to its axle heights, and settle its bounce. */
void func_8030DB7C(void)
{
    s32 i;
    s32 j;

    D_80322CB4->pos.x = D_80322BEC->pos.x;
    D_80322C6C->pos.x = D_80322BEC->pos.x;
    D_80322CB4->chassisPos.x = D_80322BEC->pos.x;
    D_80322CB4->pos.z = D_80322BEC->pos.z;
    D_80322C6C->pos.z = D_80322BEC->pos.z;
    D_80322CB4->chassisPos.z = D_80322BEC->pos.z;
    D_80322CB4->chassisPos.y = D_80322BEC->pos.y - D_80322BEC->model->min.y;
    D_80322CB4->angle[1] = D_80322BEC->angle[1];
    D_80322C6C->angle[1] = D_80322BEC->angle[1];
    D_80322CB4->chassisAngle[1] = D_80322BEC->angle[1];
    D_80322CB4->angle[0] = AngleAtan2Lerp((D_80322CB4->dims[1] - D_80322CB4->rearY) - (D_80322CB4->dims[0] - D_80322CB4->frontY),
                                          D_80322CB4->frontZ - D_80322CB4->rearZ);
    D_80322CB4->angle[2] = 0;
    D_80322CB4->slot = (s32)D_80322BEC;
    for (i = 0; i < 10; i++) {
        if (D_80322CB4 == gRacerObjs[i]) {
            for (j = 0; j < 4; j++) {
                if (i == gTruckPickMap[j]) {
                    func_8030D73C(j);
                    return;
                }
            }
            return;
        }
    }
}

/* Turn the camera a step (1/8) towards the current truck, offset by
 * angle[0] (pitch) and angle[1] (yaw). */
void func_8030DCC0(s32 *angle)
{
    float dz;
    float dx;
    float dist;

    dz = D_80322CB4->pos.z - gCamera->eye.z;
    dz *= dz;
    dx = D_80322CB4->pos.x - gCamera->eye.x;
    dx *= dx;
    dx = sqrtf(dz + dx);
    dist = sqrtf(dx + dz);
    gCamera->angle[1] += ((AngleAtan2Lerp(D_80322CB4->pos.x - gCamera->eye.x, D_80322CB4->pos.z - gCamera->eye.z) - gCamera->angle[1]) + angle[1]) >> 3;
    gCamera->angle[0] += ((AngleAtan2Lerp(D_80322CB4->pos.y - gCamera->eye.y, dist) - gCamera->angle[0]) + angle[0]) >> 3;
}

/* Clear the front-end input and screen state. */
void func_8030DDF8(void)
{
    gPadInputPressed[0] &= 0xC083;
    D_80322C3C = 0;
    D_80322C64 = 0;
    D_80322B54 = 0;
    D_80322C10 = 0;
    gPadInputPressed[1] &= 0xC083;
}

/* Depth keys (viewDepth[0]) that keep the turntable scene drawn in order,
 * from the deepest truck platform. */
void func_8030DE48(void)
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
    depth = D_80095FA0[29]->viewDepth[0];
    for (i = 1; i < 4; i++) {
        d = D_80095FA0[29 + i]->viewDepth[0];
        if (depth < d) {
            depth = d;
            front = i;
        }
    }
    if (D_80322C70 < 2) {
        depth += 200.0f;
        for (front = 0; front < 10; front++) {
            D_80095FA0[11 + front]->viewDepth[0] = depth;
        }
        D_80095FA0[19]->viewDepth[0] = depth + 1.0f;
        for (front = 0; front < 4; front++) {
            D_80095FA0[33 + front]->viewDepth[0] = depth - 1.0f;
        }
        for (front = 0; front < 32; front++) {
            D_80095FA0[57 + front]->viewDepth[0] = depth + 2.0f;
        }
    } else if (D_80322C70 == 2) {
        if (D_80095FA0[48]->viewDepth[0] < D_80095FA0[50]->viewDepth[0]) {
            depth = D_80095FA0[48]->viewDepth[0];
        } else {
            depth = D_80095FA0[50]->viewDepth[0];
        }
        step = depth / 18.0f;
        D_80095FA0[11]->viewDepth[0] = depth - step;
        D_80095FA0[19]->viewDepth[0] = depth - step * 3.0f;
        D_80095FA0[33 + ((front + 1) & 3)]->viewDepth[0] = depth - step * 4.0f;
        D_80095FA0[29 + front]->viewDepth[0] = depth - step * 5.0f;
        D_80095FA0[20]->viewDepth[0] = depth - step * 6.0f;
        D_80095FA0[14]->viewDepth[0] = depth - step * 7.0f;
        /* one key for two objects: retail stores the same register twice */
        a = depth - step * 9.0f;
        D_80095FA0[16]->viewDepth[0] = a;
        D_80095FA0[18]->viewDepth[0] = a;
        b = depth - step * 10.0f;
        D_80095FA0[33 + ((front - 1) & 3)]->viewDepth[0] = b;
        D_80095FA0[33 + ((front + 1) & 3)]->viewDepth[0] = b;
        c = depth - step * 11.0f;
        D_80095FA0[29 + ((front - 1) & 3)]->viewDepth[0] = c;
        D_80095FA0[29 + ((front + 1) & 3)]->viewDepth[0] = c;
        e = depth - step * 12.0f;
        D_80095FA0[15]->viewDepth[0] = e;
        D_80095FA0[17]->viewDepth[0] = e;
        D_80095FA0[12]->viewDepth[0] = depth - step * 14.0f;
        D_80095FA0[33 + ((front - 2) & 3)]->viewDepth[0] = depth - step * 15.0f;
        D_80095FA0[29 + ((front - 2) & 3)]->viewDepth[0] = depth - step * 16.0f;
        for (front = 0; front < 32; front++) {
            D_80095FA0[57 + front]->viewDepth[0] = depth + 2.0f * step;
        }
    } else {
        D_80095FA0[12]->viewDepth[0] = D_80095FA0[11]->viewDepth[0] - 1;
        D_80095FA0[33 + gPlayerTruckPick[gContinuePlayer]]->viewDepth[0] = D_80095FA0[29 + gPlayerTruckPick[gContinuePlayer]]->viewDepth[0] + 1;
    }
}

/* Swap the truck in slot `slot` with its alternative (gTruckPickMap[slot]
 * and [slot + 4]), keeping its place on the platform; in two-player mode
 * player 2 cannot take a truck of player 1's group. Unless `quiet`, the new
 * truck drops in from above with sound 0x294. */
void func_8030E308(s32 slot, s32 quiet)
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
    if (D_80322C70 == 1 && quiet == 0) {
        D_80322B68[slot].state = 1;
        D_80322B68[slot].timer = 0;
    }
    func_8030D6DC(slot);
    pos = D_80322CB4->pos;
    angle = *(FeAngles *)D_80322CB4->angle;
    ObjFreeFromList2000((SceneObject *)D_80322CB4);
    swap = gTruckPickMap[slot];
    gTruckPickMap[slot] = gTruckPickMap[slot + 4];
    gTruckPickMap[slot + 4] = swap;
    func_8030D6DC(slot);
    GfxWaitIdle(0);
    TruckLoadAsset(D_80322CB4->kind);
    D_80322CB4->pos = pos;
    *(FeAngles *)D_80322CB4->angle = angle;
    D_80322CB4->slot = (s32)D_80095FA0[slot + 29];
    D_80322CB4->wheel[0].y = D_80322CB4->dims[0] - 12.0f;
    D_80322CB4->wheel[1].y = D_80322CB4->dims[0] - 12.0f;
    D_80322CB4->wheel[2].y = D_80322CB4->dims[1] - 12.0f;
    D_80322CB4->wheel[3].y = D_80322CB4->dims[1] - 12.0f;
    D_80322C00[slot] = 16.0f;
    D_80322C50[slot] = 0.0f;
    D_80322CB4->pos.y = ((D_80322BEC->pos.y - D_80322BEC->model->min.y) - (D_80322CB4->dims[0] + D_80322CB4->dims[1]) * 0.5f)
                      + (D_80322CB4->frontY + D_80322CB4->rearY) * 0.5f;
    func_8030DB7C();
    if (quiet == 0) {
        SoundPlay(0x294);
        D_80322CB4->pos.y += 704.0f;
    }
    ObjAdd((SceneObject *)D_80322CB4);
}

/* Free the turntable scene but the truck in slot `keep`, and the lights. */
void func_8030E5F4(s32 keep)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != keep) {
            ObjFreeFromList2000((SceneObject *)gRacerObjs[gTruckPickMap[i]]);
            ObjFree(D_80095FA0[29 + i]);
            ObjFree(D_80095FA0[33 + i]);
        }
    }
    for (i = 0; i < 32; i++) {
        ObjFree(D_80095FA0[57 + i]);
    }
    for (i = 0; i < 6; i++) {
        ObjFree(D_80095FA0[15 + i]);
    }
    D_80095FA0[12]->model = D_80095FA0[13]->model;
    D_80095FA0[12]->pos.x = 0.0f;
    D_80095FA0[12]->pos.z = 0.0f;
    ObjFree(D_80095FA0[13]);
    ObjFree(D_80095FA0[14]);
}

/* Move pos 1/steps of the way from `from` towards `to`. */
float func_8030E750(RacerVec3 *pos, RacerVec3 *from, RacerVec3 *to, s32 steps)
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
s32 func_8030E7FC(s32 *angle, s32 *from, s32 *to, s32 steps)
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
void func_8030EA08(void)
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

void func_8030EA7C(void)
{
    gCreditsTextX = 366;
    gCreditsTextY = 44;
    gCreditsTextUnused = 4;
    TaskCreate(ContinueTask, 0xC100);
}

/* The record-entry scene: the demo racer's truck and four sky objects
 * around it. The last two blocks set D_80322CA0's height again rather than
 * their own object's (as retail does). */
void func_8030EAC8(void)
{
    u32 image;
    u32 palette;
    s32 y;
    SceneObject *obj;
    SceneObject *obj2;
    SceneObject *obj3;

    palette = AssetDescUnpack(&D_802317D8, &image);
    ObjPoolInit();
    D_80322CB4 = gRacerObjs[gDemoRacer];
    ObjAddActive((SceneObject *)D_80322CB4);
    VehObjReset(D_80322CB4);
    y = (D_80322CB4->pos.y + D_80322CB4->wheel[0].y) - (D_80322CB4->frontY + D_80322CB4->rearY) / 2.0f;
    D_80322CA4 = ObjAllocClear(&D_802372E0[0]);
    D_80322CA4->paletteBase = palette;
    D_80322CA4->paletteTable = (s32)D_80227E90;
    D_80322CA4->tag = 0;
    D_80322CA4->imageBase = image;
    ObjAddActive(D_80322CA4);
    D_80322CA4->pos.x = D_80322CB4->pos.x;
    D_80322CA4->pos.y = y;
    D_80322CA4->pos.z = D_80322CB4->pos.z + 16.0f;
    D_80322CA4->angle[0] = 0x80000000;
    D_80322CA4->angle[1] = 0x80000000;
    D_80322CA4->angle[2] = 0;
    D_80322CB4->chassisPos.y = D_80322CA4->pos.y;
    obj = ObjAllocClear(&D_802372E0[1]);
    obj->paletteBase = D_80322CA4->paletteBase;
    obj->imageBase = D_80322CA4->imageBase;
    D_80322CA0 = obj;
    obj->paletteTable = D_80322CA4->paletteTable;
    obj->tag = 0;
    ObjAddActive(obj);
    D_80322CA0->pos.x = D_80322CB4->pos.x + 576.0f;
    D_80322CA0->pos.y = y + 256;
    D_80322CA0->pos.z = D_80322CB4->pos.z + 384.0f;
    D_80322CA0->angle[0] = 0x80000000;
    D_80322CA0->angle[1] = 0x80000000;
    D_80322CA0->angle[2] = 0;
    obj2 = ObjAllocClear(&D_802372E0[1]);
    obj2->paletteBase = D_80322CA0->paletteBase;
    obj2->imageBase = D_80322CA0->imageBase;
    D_80322B60 = obj2;
    obj2->paletteTable = D_80322CA0->paletteTable;
    obj2->tag = 0;
    ObjAddActive(obj2);
    D_80322B60->pos.x = D_80322CB4->pos.x - 544.0f;
    D_80322CA0->pos.y = y + 480;
    D_80322B60->pos.z = D_80322CB4->pos.z + 640.0f;
    D_80322B60->angle[0] = 0x80000000;
    D_80322B60->angle[1] = 0x80000000;
    D_80322B60->angle[2] = 0;
    obj3 = ObjAllocClear(&D_802372E0[1]);
    obj3->paletteBase = D_80322CA0->paletteBase;
    obj3->imageBase = D_80322CA0->imageBase;
    D_80322C7C = obj3;
    obj3->paletteTable = D_80322CA0->paletteTable;
    obj3->tag = 0;
    ObjAddActive(obj3);
    D_80322C7C->pos.x = D_80322CB4->pos.x - 960.0f;
    D_80322CA0->pos.y = y;
    D_80322C7C->pos.z = D_80322CB4->pos.z - 960.0f;
    D_80322C7C->angle[0] = 0x80000000;
    D_80322C7C->angle[1] = 0x80000000;
    D_80322C7C->angle[2] = 0;
}

/* Spawn front-end object `index` from template `tmpl` at its placement
 * (D_8031DDC4[index]: x, y, z and three angles in radians). */
void func_8030EDF0(s32 tmpl, s32 index)
{
    D_80095FA0[index] = ObjAllocClear(&D_8030C8C8[tmpl]);
    D_80095FA0[index]->paletteBase = D_80322C74;
    D_80095FA0[index]->imageBase = D_80322C8C;
    D_80095FA0[index]->paletteTable = (s32)D_802E18D0;
    D_80095FA0[index]->tag = 0;
    D_80095FA0[index]->pos.x = D_8031DDC4[index][0];
    D_80095FA0[index]->pos.y = D_8031DDC4[index][1];
    D_80095FA0[index]->pos.z = D_8031DDC4[index][2];
    D_80095FA0[index]->angle[0] = D_8031DDC4[index][3] * (-2147483648.0f / 3.1415926f);
    D_80095FA0[index]->angle[1] = D_8031DDC4[index][4] * (-2147483648.0f / 3.1415926f);
    D_80095FA0[index]->angle[2] = D_8031DDC4[index][5] * (-2147483648.0f / 3.1415926f);
}

/* Load the sheets the front-end screens of this game mode use. */
void func_8030EF04(void)
{
    gSpriteQuadOffsetS = 0;
    gSpriteSrcY = 0;
    AssetLoadFrontEndBankF();
    AssetLoadFrontEndBankE();
    switch (gGameMode) {
    case 0:
    case 2:
    case 6:
        D_80322C28 = AssetDescUnpack(&D_801C33B0, &D_80322C44);
        D_80322B58 = AssetDescUnpack(&D_801FD7C0, &D_80322C80);
        D_80322CC4 = AssetDescUnpack(&D_802E18C0, &D_80322CB0);
        D_80322C84 = AssetDescUnpack(&D_801A7990, &D_80322C40);
        D_80322CC0 = AssetDescUnpack(&D_802CAFB0, &D_80322BE0);
        D_80322C74 = AssetDescUnpack(&D_802FC0A0, &D_80322C8C);
        SkyLoad(12);
        break;
    case 4:
        if (gNewRecordRank != -1) {
    case 7:
            D_80322CC4 = AssetDescUnpack(&D_802E18C0, &D_80322CB0);
            D_8012C34C = AssetDescUnpack(&D_80227E80, &D_8009048C);
            gDigitPaletteBase = AssetDescUnpack(&gHudGlyphSheetDesc, &gDigitImageBase);
            break;
        }
        D_80322CC4 = AssetDescUnpack(&D_802E18C0, &D_80322CB0);
        D_80322C84 = AssetDescUnpack(&D_8025A7A0, &D_80322C40);
        D_80322CC0 = AssetDescUnpack(&D_802CAFB0, &D_80322BE0);
        D_80322C74 = AssetDescUnpack(&D_802FC0A0, &D_80322C8C);
        SkyLoad(12);
        break;
    }
}

/* Build the truck-select turntable (or start the record-entry / name
 * screens): spawn the 89 scene objects, link the platforms, place the four
 * trucks and the camera. */
void func_8030F0D0(void)
{
    s32 i;

    D_80322B5C = 0;
    func_8030DDF8();
    if (gNewRecordRank != -1 || gGameMode == 7) {
        if (gGameMode == 7 || D_8031DF30 == 1) {
            D_80322C70 = 6;
            func_80314EE8();
        } else {
            D_80322C70 = 5;
            func_80314B4C();
            func_8030D690(30, 30);
        }
    } else {
        gCabinetLamps |= 0xC0;
        ObjPoolInit();
        for (i = 0; i < sizeof(D_803205E8) / sizeof(D_803205E8[0]); i++) {
            func_8030EDF0(D_803205E8[i], i);
            if (i == 33 || i == 34 || i == 35 || i == 36) {
                D_80095FA0[i]->flags |= 0x8000;
            }
            ObjAdd(D_80095FA0[i]);
        }
        D_80095FA0[12]->slot = (s32)D_80095FA0[11];
        D_80095FA0[13]->pos.x += 65000.0f;
        D_80095FA0[13]->pos.z += 65000.0f;
        D_80095FA0[14]->slot = (s32)D_80095FA0[11];
        D_80095FA0[33]->slot = (s32)D_80095FA0[12];
        D_80095FA0[34]->slot = (s32)D_80095FA0[12];
        D_80095FA0[35]->slot = (s32)D_80095FA0[12];
        D_80095FA0[36]->slot = (s32)D_80095FA0[12];
        D_80095FA0[29]->slot = (s32)D_80095FA0[33];
        D_80095FA0[30]->slot = (s32)D_80095FA0[34];
        D_80095FA0[31]->slot = (s32)D_80095FA0[35];
        D_80095FA0[32]->slot = (s32)D_80095FA0[36];
        D_80322B88 = D_80095FA0[57]->model;
        D_80322C88 = D_80095FA0[65]->model;
        D_80322CA8 = D_80095FA0[73]->model;
        D_80322CD0 = D_80095FA0[81]->model;
        for (i = 0; i < 11; i++) {
            D_80095FA0[i]->pos.x += 32000.0f;
            D_80095FA0[i]->pos.z += 65000.0f;
        }
        D_80095FA0[9]->slot = (s32)D_80095FA0[12];
        D_80095FA0[10]->slot = (s32)D_80095FA0[12];
        if (gContinuing == 0) {
            for (i = 0; i < 11; i++) {
                ObjFree(D_80095FA0[i]);
            }
        } else {
            func_8030E5F4(D_800D531C[gContinuePlayer]);
        }
        for (i = 0; i < 4; i++) {
            D_80322C50[i] = 0.0f;
            D_80322C00[i] = 0.0f;
            func_8030D6DC(i);
            D_80322BEC->angle[1] = (i << 30) + 0x20000000;
            D_80322CB4->pos.y = ((D_80322BEC->pos.y - D_80322BEC->model->min.y) - (D_80322CB4->dims[0] + D_80322CB4->dims[1]) * 0.5f)
                              + (D_80322CB4->frontY + D_80322CB4->rearY) * 0.5f;
            func_8030DB7C();
            ObjAdd((SceneObject *)D_80322CB4);
        }
        if (gContinuing == 0) {
            gCamera->eye.x = D_8031E5DC[0].x;
            gCamera->eye.y = D_8031E5DC[0].y;
            gCamera->eye.z = D_8031E5DC[0].z;
            gCamera->angle[0] = D_8031E624[0].v[0];
            gCamera->angle[1] = D_8031E624[0].v[1];
            gCamera->angle[2] = D_8031E624[0].v[2];
            D_80322C70 = 0;
            D_80322BCC = 1.0f;
            D_80322C94 = -1;
            D_80322C64 = 20;
        } else {
            gCamera->eye.x = D_8031E5DC[2].x;
            gCamera->eye.y = D_8031E5DC[2].y;
            gCamera->eye.z = D_8031E5DC[2].z;
            gCamera->angle[0] = D_8031E624[2].v[0];
            gCamera->angle[1] = D_8031E624[2].v[1];
            gCamera->angle[2] = D_8031E624[2].v[2];
            D_80322C70 = 7;
        }
    }
    SoundPlay(0x417);
}

/* Blit image rectangle r at its own size (D_80322B90). */
void func_8030F5F8(FeRect *r, u32 texture, u32 palette, s32 flags)
{
    DrawBlit *b = &D_80322B90;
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
void func_8030F754(FeRect *r, u32 texture, u32 palette, s32 flags, s32 width, s32 height)
{
    DrawBlit *b = &D_80322B90;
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
void func_8030F8A8(s32 screen)
{
    FeRect r = { 0xAE, 0x120, 0, 0, 0xA4, 0x3A };

    r.y += D_80322B5C;
    switch (screen) {
    case 0:
    case 1:
        r.s = 0;
        func_8030F5F8(&r, D_80322CB0 + 0x14B00, D_80322CC4 + 32, 0x900);
        break;
    case 2:
    case 3:
        r.s = 0;
        func_8030F5F8(&r, D_80322CB0 + 0x12E00, D_80322CC4 + 64, 0x900);
        break;
    case 7:
    case 8:
    case 13:
        r.s = 0;
        func_8030F5F8(&r, D_80322CB0 + 0x11100, D_80322CC4 + 96, 0x900);
        break;
    case 9:
    case 10:
        r.s = 0;
        func_8030F5F8(&r, D_80322CB0 + 0xF400, D_80322CC4 + 128, 0x900);
        break;
    case 5:
    case 6:
        r.s = 0;
        func_8030F5F8(&r, D_80322CB0 + 0xD700, D_80322CC4 + 160, 0x900);
        break;
    }
}

/* The front-end frame: the bottom panel (two halves), the two animated
 * flags, and the screen title. */
void func_8030FA1C(void)
{
    FeRect left = { 0, 0x120, 0, 0, 0x100, 0x66 };
    FeRect right = { 0x100, 0x120, 0xFF, 0, -0xFE, 0x66 };
    FeRect flag;

    left.y += D_80322B5C;
    right.y += D_80322B5C;
    func_8030F5F8(&left, D_80322CB0, D_80322CC4, 0x100);
    func_8030F754(&right, D_80322CB0, D_80322CC4, 0x100, 256, 102);
    SpritePingPongStep();
    flag.x = 420;
    flag.y = D_80322B5C + 307;
    flag.s = gSpriteQuadOffsetS;
    flag.t = gSpriteSrcY;
    flag.w = 86;
    flag.h = 82;
    func_8030F754(&flag, D_80322CB0 + 0x8500, D_80322CC4 + 192, 0x900, 64, 61);
    flag.x = 32;
    flag.y = D_80322B5C + 307;
    flag.s = gSpriteQuadOffsetS;
    flag.t = gSpriteSrcY;
    flag.w = 86;
    flag.h = 82;
    func_8030F754(&flag, D_80322CB0 + 0x3300, D_80322CC4 + 224, 0x900, 64, 64);
    func_8030F8A8(D_80322C70);
}

/* Screen 0: the camera flies in to the player's truck over 20 frames. */
void func_8030FC20(void)
{
    if (D_80322C10 == 2) {
        SoundPlayInOwnSlot(0x459);
    }
    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    func_8030E750(&gCamera->eye, &D_8031E5DC[0], &D_8031E5DC[1], 20);
    func_8030E7FC(gCamera->angle, D_8031E624[0].v, D_8031E624[1].v, 20);
    func_8030DB7C();
    if (D_80322C10 < 19) {
        D_80322C10++;
    } else {
        func_8030DDF8();
        D_80322C70 = 1;
        D_80322B54 = 0x2000000;
        D_80322BF0 = 0;
        gManualShift[gContinuePlayer] = 0;
        func_8030D690(15, 10);
    }
}

/* Raise the platform of slot `slot` by 16 up to 256 above its place. */
void func_8030FD24(s32 slot)
{
    float base;

    base = D_8031DDC4[29 + slot][1];
    if (D_80322BEC->pos.y < base + 256.0f) {
        if (D_80322BEC->pos.y == base) {
            SoundPlay(0x20D);
        }
        D_80322BEC->pos.y += 16.0f;
        D_80322CB4->pos.y += 16.0f;
        func_8030D73C(slot);
    }
}

/* Lower it by 16 back to its place. */
void func_8030FDDC(s32 slot)
{
    float y;

    y = D_80322BEC->pos.y;
    if (D_8031DDC4[29 + slot][1] < y) {
        D_80322BEC->pos.y = y - 16.0f;
        D_80322CB4->pos.y -= 16.0f;
        func_8030D73C(slot);
    }
}

/* The stats panel of the player's truck at height y: four bars and the
 * truck's name. */
void func_8030FE50(s32 y)
{
    FeRect r = { 0xA0, 0, 0, 0, 0xC0, 0x3C };
    s32 i;
    s32 truck;
    float *bar;

    r.y = y;
    func_8030F5F8(&r, D_80322C40 + 0x4700, D_80322C84 + 0x120, 0x900);
    truck = gDefaultRacerTrucks[gTruckPickMap[gPlayerTruckPick[gContinuePlayer]]];
    r.x += 85;
    r.y += 6;
    r.s = 216;
    r.w = 20;
    r.h = 9;
    bar = D_8032074C[truck];
    for (i = 0; i < 4; i++) {
        func_8030F754(&r, D_80322C40, D_80322C84 + 0x140, 0x100, bar[i] * 91.0f, 9);
        r.y += 12;
    }
    TextSetFont(1);
    gTextPalette = 0x60;
    gTextScale = 1.1f;
    gTextFlags |= 4;
    TextDraw(256, y + 65, D_8031E734[truck]);
    TextSetFont(0);
}

/* Screen 1 panel: slide the stats panel in. */
void func_8031003C(void)
{
    if (D_80322C64 > 0) {
        D_80322C64--;
    }
    func_8030FE50(19 - D_80322C64 * 4);
    func_80313A6C(200, 358, 0);
}

/* Turn the turntable by D_80322C3C: place the four platforms on their
 * circle, raise the one at the front, lower the others, and turn each
 * platform to face its direction. */
void func_80310094(void)
{
    float c;
    float s;
    s32 i;
    u32 a;
    s32 cur;
    s32 target;

    D_80322BF0 += D_80322C3C;
    c = AngleCosLerp(-D_80322BF0);
    s = AngleSinLerp(-D_80322BF0);
    for (i = 0; i < 4; i++) {
        func_8030D6DC(i);
        D_80322BEC->pos.x = D_8031DDC4[29 + i][0] * c - D_8031DDC4[29 + i][2] * s;
        D_80322BEC->pos.z = D_8031DDC4[29 + i][0] * s + D_8031DDC4[29 + i][2] * c;
        a = (i << 30) + D_80322BF0;
        if (a + 0x20000000 <= 0x20000000) {
            if (D_80322C3C >= 0) {
                func_8030FD24(i);
            } else {
                func_8030FDDC(i);
            }
            D_80322BEC->angle[1] += D_80322B54;
        } else if (a <= 0x20000000) {
            if (D_80322C3C <= 0) {
                func_8030FD24(i);
            } else {
                func_8030FDDC(i);
            }
            D_80322BEC->angle[1] += D_80322B54;
        } else {
            target = a + 0xA0000000;
            cur = D_80322BEC->angle[1];
            if (cur != target) {
                cur &= 0xFE000000;
                D_80322BEC->angle[1] = cur;
                if (cur < target) {
                    D_80322BEC->angle[1] = cur + 0x4000000;
                    if (target < D_80322BEC->angle[1]) {
                        D_80322BEC->angle[1] = target;
                    }
                } else {
                    D_80322BEC->angle[1] = cur - 0x4000000;
                    if (D_80322BEC->angle[1] < target) {
                        D_80322BEC->angle[1] = target;
                    }
                }
            }
        }
        func_8030DB7C();
    }
}

/* Screen 1: truck select. A truck button swaps the truck; the stick turns
 * the turntable after a short hold; A or the time running out picks the
 * truck at the front. */
void func_80310254(void)
{
    float stick;
    s32 pick;

    stick = gPadControls[gContinuePlayer].steer;
    if (gNumPlayers == 1) {
        PadComboCounters();
    }
    pick = TruckSelectReadButton();
    if (pick >= 0) {
        func_8030E308(pick, 0);
        return;
    }
    if (!(D_80322BF0 & 0x3FFFFFFF)) {
        gPlayerTruckPick[gContinuePlayer] = -D_80322BF0 / 0x40000000;
        if (gPlayerTruckPick[gContinuePlayer] < 0) {
            gPlayerTruckPick[gContinuePlayer] += 4;
        }
        if (gRaceTimeLeft != 0 && (stick < -0.3f || stick > 0.3f)) {
            if (D_80322C10 != 0) {
                D_80322C10++;
            } else {
                D_80322C10 = 10;
            }
        } else {
            D_80322C10 = 0;
            D_80322C3C = 0;
            goto turn;
        }
    } else {
        D_80322C10 = 10;
    }
    if (D_80322C10 < 10) {
        return;
    }
    if (stick < -0.3f || stick > 0.3f) {
        D_80322C3C = (stick < -0.3f) ? -0x2000000 : 0x2000000;
        D_80322B54 = -D_80322C3C;
    }
turn:
    func_80310094();
    if (((gPadInputPressed[gContinuePlayer] & 0x20) || gRaceTimeLeft == 0) && D_80322C3C == 0) {
        gRaceTimeLeft = 0;
        D_80322C70 = 2;
        func_8030DDF8();
        SoundPlayInOwnSlot(0x45C);
        SoundPlay(0x1FB);
        D_800D531C[gContinuePlayer] = gPlayerTruckPick[gContinuePlayer];
        D_8010232C[gContinuePlayer] = gTruckPickMap[gPlayerTruckPick[gContinuePlayer]];
        SoundPlayInOwnSlot(0x45C);
    }
    func_80313B80();
}

/* Place the 32 turntable lights between each platform's centre and their
 * own places, by the factor D_80322BCC. */
void func_80310538(void)
{
    s32 i;
    s32 j;
    float x;
    float z;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) {
            x = D_8031DDC4[57 + i * 8 + j][0] - D_8031DDC4[29 + i][0];
            z = D_8031DDC4[57 + i * 8 + j][2] - D_8031DDC4[29 + i][2];
            D_80095FA0[57 + i * 8 + j]->pos.x = x * D_80322BCC + D_8031DDC4[29 + i][0];
            D_80095FA0[57 + i * 8 + j]->pos.z = z * D_80322BCC + D_8031DDC4[29 + i][2];
        }
    }
}

/* Screen 2: the other trucks sink away, the lights pull in and out, the
 * camera moves to the shift choice; then screen 3. */
void func_803105E8(void)
{
    s32 i;

    if (D_80322C10 >= 8 && D_80322C10 < 20) {
        for (i = 0; i < 4; i++) {
            if (i != gPlayerTruckPick[gContinuePlayer]) {
                func_8030D6DC(i);
                D_80322BEC->pos.y -= 64.0f;
                D_80322CB4->pos.y -= 64.0f;
                D_80322C6C->pos.y -= 64.0f;
                func_8030DB7C();
            }
        }
    }
    if (D_80322C10 < 8 || D_80322C10 >= 16) {
        if (D_80322C10 >= 16) {
            D_80322BCC -= 0.24f;
        } else {
            D_80322BCC += 0.24f;
        }
        func_80310538();
    }
    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    func_8030E750(&gCamera->eye, &D_8031E5DC[1], &D_8031E5DC[2], 24);
    func_8030E7FC(gCamera->angle, D_8031E624[1].v, D_8031E624[2].v, 24);
    D_80322BEC->angle[1] += 0xFF000000;
    func_8030DB7C();
    if (D_80322C10 == 23) {
        func_8030E5F4(gPlayerTruckPick[gContinuePlayer]);
        func_8030DDF8();
        D_80322C70 = 3;
        func_8030D690(10, 8);
    }
    D_80322C10++;
}

/* Screen 3: the automatic / manual shift choice (two signs sliding in on
 * screen 2). */
void func_8031080C(void)
{
    FeRect a = { -0x16B, 0x21, 0, 0, 0xE8, 0x60 };
    FeRect b = { 0x288, 0x21, 0, 0, 0xE8, 0x60 };
    u32 textureA;
    u32 textureB;
    u32 paletteA;
    u32 paletteB;

    if (D_80322C70 == 2) {
        func_8030FE50(4 - D_80322C10 * 4);
        a.x += D_80322C10 * 16;
        b.x -= D_80322C10 * 16;
    } else {
        a.x = 21;
        b.x = 264;
    }
    if (gManualShift[gContinuePlayer] == 0) {
        textureA = D_80322BE0 + 0x12000;
        textureB = D_80322BE0;
        paletteA = D_80322CC0 + 0x400;
        paletteB = D_80322CC0 + 0x800;
    } else {
        textureA = D_80322BE0 + 0x6000;
        textureB = D_80322BE0 + 0xC000;
        paletteA = D_80322CC0 + 0x600;
        paletteB = D_80322CC0 + 0x400;
    }
    func_8030F5F8(&a, textureA, paletteA, 0x4900);
    func_8030F5F8(&b, textureB, paletteB, 0x4900);
    func_80313A6C(200, 358, 0);
}

/* Shift choice: turn the truck; once func_8030CDD4 confirms, wait ten
 * frames and for both shift voice clips (0x45F, 0x462) to end, keep the
 * truck's position in D_80322C2C, then give player 2 his turn from screen
 * 0 (two players) or go on to screen 4. */
void func_803109A0(void)
{
    s32 slot;
    s32 i;

    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    D_80322C6C->angle[1] = D_80322BEC->angle[1] += -0x1000000;
    D_80322CB4->angle[1] = D_80322BEC->angle[1];
    D_80322CB4->chassisAngle[1] = D_80322BEC->angle[1];
    if (D_80322C3C == 0) {
        D_80322C3C = func_8030CDD4();
        D_80322C64 = 10;
    } else {
        if (D_80322C64 > 0) {
            D_80322C64--;
        }
        if (D_80322C64 == 0) {
            slot = SoundFindSlot(0x45F);
            if (slot == -1 && SoundFindSlot(0x462) == slot) {
                D_80322C70++;
                func_8030DDF8();
                D_80322C2C.x = D_80096014[gPlayerTruckPick[gContinuePlayer]]->pos.x;
                D_80322C2C.y = D_80096014[gPlayerTruckPick[gContinuePlayer]]->pos.y;
                D_80322C2C.z = D_80096014[gPlayerTruckPick[gContinuePlayer]]->pos.z;
                if (gNumPlayers >= 2 && gContinuePlayer <= 0) {
                    D_80322C70 = 0;
                    gContinuePlayer++;
                    func_8030D5DC();
                    for (i = 0; i < 4; i++) {
                        if (gTruckPickMap[i] >= 4) {
                            func_8030E308(i, 1);
                        }
                    }
                } else {
                    D_80322C70 = 4;
                }
            }
        }
    }
    func_80313B80();
    if (gNumPlayers == 1) {
        func_80313A6C(190, 358, 1);
    }
}

/* Enter the upgrade shop: take the picked truck, put the camera and the
 * truck at their first keys, then start the shop (13) or the free-race
 * screen (15). */
void func_80310BE0(void)
{
    SceneObject *a;
    SceneObject *b;
    RacerBody *body;
    s32 pick;
    s32 player;
    float dy;

    player = gContinuePlayer;
    pick = D_800D531C[player];
    gPlayerTruckPick[player] = pick;
    if (D_8010232C[player] != gTruckPickMap[pick]) {
        func_8030E308(pick, 1);
        func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    }
    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    a = D_80095FA0[11];
    b = D_80095FA0[12];
    gCamera->eye.x = D_8031E5F4[1].x;
    gCamera->eye.y = D_8031E5F4[1].y;
    gCamera->eye.z = D_8031E5F4[1].z;
    gCamera->angle[0] = D_8031E63C[1][0];
    gCamera->angle[1] = D_8031E63C[1][1];
    gCamera->angle[2] = D_8031E63C[1][2];
    D_80322BEC->pos.x = D_8031E678[0].x;
    D_80322BEC->pos.y = D_8031E678[0].y;
    D_80322BEC->pos.z = D_8031E678[0].z;
    D_80322C00[gPlayerTruckPick[gContinuePlayer]] = 0;
    body = D_80322CB4;
    body->pos.y = D_80322BEC->pos.y - D_80322BEC->model->min.y - (body->dims[0] + body->dims[1]) * 0.5f
                + (body->frontY + body->rearY) * 0.5f;
    func_8030DB7C();
    dy = D_8031E5F4[1].y - D_8031E5F4[0].y;
    a->pos.y += dy;
    b->pos.y += dy;
    D_80322C6C->pos.y += dy;
    D_80322B5C = 0;
    D_80322BF0 = gCamera->angle[1];
    a->angle[1] = gCamera->angle[1];
    b->angle[1] = gCamera->angle[1];
    func_8030DDF8();
    if (gFreeRaceWon == 0) {
        gContinuing = 0;
        D_80322C70 = 13;
        func_8030EA7C();
        func_8030D690(20, 20);
    } else {
        D_80322C70 = 15;
        ArcadeStubCount(0x6B);
        gFreeRaceWon = 0;
        func_8030D690(2, 2);
    }
    if (gQualifyMode == 1) {
        gContinuing = gQualifyMode;
    } else if (D_80322C70 == 13) {
        MusicPlayAtMusicVolume(9);
    }
    D_80322BD0 = D_80322BE8 = 5;
    D_80322B54 = 1;
    D_80322C14 = 192;
    D_800903C8 = 0;
    D_80322BD4 = 32;
    D_80322C90 = 0.0f;
    D_80322B78 = 0;
    SoundPlay(0x429);
}

/* Shop screen exit check: B or the clock running out leaves; a continue
 * goes to the continue screen (8), else the game-over screen (14). */
void func_80310F0C(void)
{
    if (gPadInputPressed[gContinuePlayer] & 0x10000) {
        gRaceTimeLeft = 0;
        gContinuing = 0;
    }
    if (gRaceTimeLeft == 0 || gRaceTimeLeft > 0x80000000 || gContinuing != 0) {
        TaskKillClass(0xC100, 0xC100);
        if (gContinuing != 0) {
            SoundStopSlot(0);
            func_8030DDF8();
            D_80322B54 = 1;
            D_80322C70 = 8;
            func_8030D690(20, 20);
            func_8030EA08();
            SoundPlayInOwnSlot(0x489);
            MusicPlayAtMusicVolume(12);
            return;
        }
        func_8030DDF8();
        gGameMode = 4;
        D_80322C70 = 14;
        func_8030D690(3, 3);
        ClockStartCountdown();
    }
}

/* GAME OVER: when the clock runs out, leave the front end for the
 * attract mode (game mode 6), clearing both players' cash. */
void func_80311030(void)
{
    if (gRaceTimeLeft == 0) {
        ClockStopCountdown();
        gDemoExitRequest = 8;
        gModeChangeCode = 5;
        gGameMode = 6;
        gLinkHeaderFlags = 0;
        D_80322C70 = -1;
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
void func_80311174(void)
{
    if (gRaceTimeLeft == 0) {
        SoundStopSlot(0);
        func_8030DDF8();
        D_80322B54 = 1;
        D_80322C70 = 8;
        func_8030D690(20, 20);
        func_8030EA08();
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

/* Move the menu cursor D_80322BE8 up or down through count rows, wrapping,
 * with a click. The second argument is not used. */
void func_80311270(s32 count, s32 unused)
{
    s32 old = D_80322BE8;

    if (gPadInputPressed[gContinuePlayer] & 0x04800000) {
        D_80322BE8 = old - 1;
    } else if (gPadInputPressed[gContinuePlayer] & 0x03000000) {
        D_80322BE8 = old + 1;
    }
    if (D_80322BE8 >= count) {
        D_80322BE8 = 0;
    } else if (D_80322BE8 < 0) {
        D_80322BE8 = count - 1;
    }
    if (old != D_80322BE8) {
        SoundPlay(0x432);
        D_80322C10++;
    }
}

/* Draw the upgrade shop: the panel sliding in from the left (D_80322B78),
 * five item rows with the cursor, a bar per item level, the exit row, the
 * blinking cursor frame and the player's cash. */
void func_80311338(void)
{
    FeRect r;
    RaceTuning *tuning;
    s32 *level;
    s32 sel;
    s32 i;
    s32 n;

    sel = D_80322BE8;
    r.x = 0;
    r.y = 0;
    r.w = 239;
    r.h = 298;
    func_8030F5F8(&r, 0, 0, 0);
    if (D_80322C70 == 13 || D_80322C70 == 14) {
        r.x = 231;
        r.y = 31;
        r.w = 512;
        r.h = 264;
        func_8030F5F8(&r, 0, 0, 0x2000);
    }
    r.w = 210;
    r.s = 0;
    r.t = 0;
    r.h = 46;
    /* Written 27 - n + D_80322B78 so that fold keeps retail's
     * (D_80322B78 + 27) - n; here and below. */
    for (i = 0; i < 5; i++) {
        r.x = 27 - (i + 1) * 216 + D_80322B78;
        if (r.x > 27) {
            r.x = 27;
        }
        r.y = i * 40 + 31;
        func_8030F754(&r, D_80322C40 + 0x3000, D_80322C84 + 0x60, 0x900, 210, 38);
    }
    r.x = 27;
    r.w = 104;
    r.h = 18;
    for (i = 0; i < 5; i++) {
        r.x = 27 - (i + 1) * 216 + D_80322B78;
        if (r.x > 27) {
            r.x = 27;
        }
        r.y = i * 40 + 44;
        r.x += 3;
        r.t = i * r.h;
        if (i != sel) {
            r.s = 0;
            func_8030F754(&r, D_80322C40 + 0x7600, D_80322C84 + 0x20, 0x900, 92, 18);
        } else {
            r.s = 104;
            func_8030F754(&r, D_80322C40 + 0x7600, D_80322C84, 0x900, 92, 18);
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
            r.x = 134 - (i + 1) * 216 + D_80322B78;
            if (r.x > 134) {
                r.x = 134;
            }
            r.y = i * 40 + 43;
            r.w = *level;
            if (r.w > 10) {
                r.w = 10;
            }
            r.w = r.w * 9.7f;
            func_8030F5F8(&r, D_80322C40 + 0xA300, D_80322C84 + 0x40, 0x900);
        }
    }
    r.x = D_80322B78 - 1271;
    if (r.x > 25) {
        r.x = 25;
    }
    r.y = 231;
    r.w = 210;
    r.h = 46;
    r.s = 0;
    r.t = 0;
    r.x += 2;
    func_8030F5F8(&r, D_80322C40 + 0x1900, D_80322C84 + 0x80, 0x900);
    D_80322C10 -= gFrameTicks;
    if (D_80322C10 < -20) {
        D_80322C10 = 20;
    }
    if (D_80322C70 == 8 && D_80322C10 >= 0) {
        r.x = D_80322B78 - 1253;
        if (r.x > 43) {
            r.x = 43;
        }
        r.y = 243;
        r.w = 182;
        r.h = 30;
        r.s = 0;
        r.t = 0;
        r.x += 2;
        func_8030F5F8(&r, D_80322C40 + 0x6500, D_80322C84 + 0xA0, 0x900);
    }
    if (D_80322C70 == 8) {
        r.x = 23 - (sel + 1) * 216 + D_80322B78;
        if (r.x > 23) {
            r.x = 23;
        }
        i = (sel != 5) ? 5 : 0; /* retail reuses i's register */
        r.y = sel * 40 + 27;
        r.w = 216;
        r.h = 50;
        r.s = 0;
        r.t = 0;
        func_8030F754(&r, D_80322C40, D_80322C84 + 0xC0, 0x900, 216, 50 - i);
    }
    r.y = D_80322C14 + 43;
    if (D_80322C70 == 8 && r.y < 400) {
        n = func_803146C0(3);
        r.x = 384;
        r.w = 128;
        r.h = 256;
        r.s = D_80320858[n];
        r.t = 0;
        func_8030F5F8(&r, D_80322BE0 + (D_80320868[n] << 8), D_80322CC0 + 0x200, 0x4900);
    }
    if (D_80322B78 < 1296) {
        D_80322B78 += 50;
    } else {
        D_80322B78 = 1296;
    }
    TextDrawMoneyCentered(gPlayerCash[gContinuePlayer] * 10000);
    func_80313A6C(200, 358, 2);
}

/* Not referenced by any code. */
const char D_8032098C[] = "XXX PLACE";

/* The upgrade shop: animate the shop scenery (each item's piece slides in
 * when its row is selected), move the cursor and buy; A/Start on the exit
 * row or the clock running out leaves the shop. */
void func_803119CC(void)
{
    RacerVec3 r;
    RacerVec3 v;
    s32 i;
    float d; /* slide distance, then the sine (one register in retail) */
    float ax, ay, az; /* offsets of items 0, 1 and 3: separate variables, */
    float bx, by, bz; /* which local-alloc gives f20-f24 per item */
    float cx, cy, cz;
    float c;

    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    D_80322BEC->angle[1] += -0x1000000;
    func_8030DB7C();
    D_80322BD0 = D_80322BE8;
    func_80311270(6, 2);
    func_8030CB34();
    D_80322C64 += D_80322B54 << 23;
    if (D_80322C64 > 0x17FFFFFF) {
        D_80322B54 = -1;
        D_80322C64 = 0x17800000;
    } else if (D_80322C64 <= (s32)0xE8000000) {
        D_80322B54 = 1;
        D_80322C64 = -0x17800000;
    }
    for (i = 0; i < 11; i++) {
        D_80095FA0[i]->pos.x = D_8031DDC4[i][0] + 32000.0f;
        D_80095FA0[i]->pos.y = D_8031DDC4[i][1] + 65000.0f;
        D_80095FA0[i]->slot = (s32)D_80095FA0[43];
        D_80095FA0[i]->viewDepth[0] = D_80095FA0[43]->viewDepth[0] - 2;
    }
    if (D_80322BD0 != D_80322BE8) {
        D_80322C90 = 0.0f;
        D_80322CBC = 0;
    } else if (++D_80322CBC > 10 && D_80322C90 < 10000.0f) {
        D_80322C90 += 2000.0f;
    }
    if (D_80322BE8 != 5) {
        if (D_80322BD4 < 32) {
            D_80322BD4 += 4;
        }
        D_80322C14 += D_80322BD4;
        if (D_80322C14 > 384) {
            D_80322C14 = 384;
        }
    } else {
        if (D_80322C14 < 96 && D_80322BD4 > 4) {
            D_80322BD4 -= 4;
        }
        D_80322C14 -= D_80322BD4;
        if (D_80322C14 < 0) {
            D_80322C14 = 0;
        }
    }

    /* Item 0 */
    if (D_80322BE8 != 0) {
        d = 10000.0f - D_80322C90 * 0.0f;
    } else {
        d = 10000.0f - D_80322C90;
    }
    if (d < 10000.0f) {
        D_80095FA0[5]->angle[1] = (s32)(D_80322C64 * 0.75f) + 0xA8000000;
        D_80095FA0[8]->angle[2] += 0x10000000;
    } else {
        D_80095FA0[5]->angle[1] = 0xA8000000;
    }
    D_80095FA0[6]->angle[1] = D_80095FA0[5]->angle[1];
    D_80095FA0[8]->angle[1] = D_80095FA0[5]->angle[1];
    ax = d * 0.75f;
    D_80095FA0[5]->pos.x = D_8031DDC4[5][0] + ax;
    ay = d * 0.5f;
    D_80095FA0[5]->pos.y = D_8031DDC4[5][1] + ay;
    az = d * 0.2f;
    D_80095FA0[5]->pos.z = D_8031DDC4[5][2] + az;
    d = AngleSinLerp(-D_80095FA0[5]->angle[1]);
    c = AngleCosLerp(-D_80095FA0[5]->angle[1]);
    v.x = D_8031DDC4[6][0];
    v.y = D_8031DDC4[6][1];
    v.z = D_8031DDC4[6][2];
    r.x = c * v.x - d * v.z;
    r.y = v.y;
    r.z = d * v.x + c * v.z;
    D_80095FA0[6]->pos.x = D_8031DDC4[5][0] + r.x + ax;
    D_80095FA0[6]->pos.y = D_8031DDC4[5][1] + r.y + ay;
    D_80095FA0[6]->pos.z = D_8031DDC4[5][2] + r.z + az;
    D_80095FA0[6]->viewDepth[0] = D_80095FA0[5]->viewDepth[0] - 1;
    v.x = D_8031DDC4[8][0];
    v.y = D_8031DDC4[8][1];
    v.z = D_8031DDC4[8][2];
    r.x = c * v.x - d * v.z;
    r.y = v.y;
    r.z = d * v.x + c * v.z;
    D_80095FA0[8]->pos.x = D_8031DDC4[5][0] + r.x + ax;
    D_80095FA0[8]->pos.y = D_8031DDC4[5][1] + r.y + ay;
    D_80095FA0[8]->pos.z = D_8031DDC4[5][2] + r.z + az;
    D_80095FA0[8]->viewDepth[0] = D_80095FA0[5]->viewDepth[0] - 2;

    /* Item 1 */
    if (D_80322BE8 != 1) {
        d = 10000.0f - D_80322C90 * 0.0f;
    } else {
        d = 10000.0f - D_80322C90;
    }
    D_80095FA0[3]->angle[1] = 0xDA000000;
    D_80095FA0[3]->angle[0] = 0xF0000000;
    bx = d * 0.75f;
    D_80095FA0[3]->pos.x = D_8031DDC4[3][0] + bx;
    by = d * 0.35000002f;
    D_80095FA0[3]->pos.y = D_8031DDC4[3][1] + by;
    bz = d * 0.2f;
    D_80095FA0[3]->pos.z = D_8031DDC4[3][2] + bz - 128.0f;
    D_80095FA0[2]->angle[1] = D_80095FA0[3]->angle[1];
    D_80095FA0[2]->angle[0] = 0x0E38E394;
    d = AngleSinLerp(-D_80095FA0[3]->angle[1]);
    c = AngleCosLerp(-D_80095FA0[3]->angle[1]);
    v.x = D_8031DDC4[2][0];
    v.y = D_8031DDC4[2][1];
    v.z = D_8031DDC4[2][2];
    r.x = c * v.x - d * v.z;
    r.y = v.y;
    r.z = d * v.x + c * v.z;
    D_80095FA0[2]->pos.x = D_8031DDC4[3][0] + r.x + bx;
    D_80095FA0[2]->pos.y = D_8031DDC4[3][1] + r.y + by - 16.0f;
    D_80095FA0[2]->pos.z = D_8031DDC4[3][2] + r.z + bz;
    D_80095FA0[3]->viewDepth[0] = D_80095FA0[2]->viewDepth[0] - 1;

    /* Item 2 */
    if (D_80322BE8 != 2) {
        d = 10000.0f - D_80322C90 * 0.0f;
    } else {
        d = 10000.0f - D_80322C90;
    }
    D_80095FA0[4]->pos.x = D_8031DDC4[4][0] + d * 0.75f;
    D_80095FA0[4]->pos.y = D_8031DDC4[4][1] + d * 0.2f;
    D_80095FA0[4]->pos.z = D_8031DDC4[4][2] + d * 0.2f;
    D_80095FA0[4]->angle[1] = 0x10000000;

    /* Item 3 */
    if (D_80322BE8 != 3) {
        d = 10000.0f - D_80322C90 * 0.0f;
    } else {
        d = 10000.0f - D_80322C90;
    }
    D_80095FA0[0]->angle[1] = 0x60000000;
    D_80095FA0[1]->angle[1] = D_80095FA0[0]->angle[1];
    /* fold turns this into D_80322C64 + (rand + 0x10000000), retail's order */
    D_80095FA0[1]->angle[2] = D_80322C64 + 0x10000000 + RandRangeA(0x2000000);
    cx = d * 0.75f;
    D_80095FA0[0]->pos.x = D_8031DDC4[0][0] + cx;
    cy = d * 0.049999997f;
    D_80095FA0[0]->pos.y = D_8031DDC4[0][1] + cy;
    cz = d * 0.2f;
    D_80095FA0[0]->pos.z = D_8031DDC4[0][2] + cz;
    d = AngleSinLerp(-D_80095FA0[0]->angle[1]);
    c = AngleCosLerp(-D_80095FA0[0]->angle[1]);
    v.x = D_8031DDC4[1][0];
    v.y = D_8031DDC4[1][1];
    v.z = D_8031DDC4[1][2];
    r.x = c * v.x - d * v.z;
    r.y = v.y;
    r.z = d * v.x + c * v.z;
    D_80095FA0[1]->pos.x = D_8031DDC4[0][0] + r.x + cx;
    D_80095FA0[1]->pos.y = D_8031DDC4[0][1] + r.y + cy;
    D_80095FA0[1]->pos.z = D_8031DDC4[0][2] + r.z + cz;

    /* Item 4 */
    if (D_80322BE8 != 4) {
        d = 10000.0f - D_80322C90 * 0.0f;
    } else {
        d = 10000.0f - D_80322C90;
    }
    if (d < 10000.0f) {
        D_80095FA0[7]->angle[1] = D_80322C64 * 0.5f + 0x30000000;
        D_80095FA0[7]->angle[0] += 0x05B05B08;
    } else {
        D_80095FA0[7]->angle[1] = 0x30000000;
    }
    D_80095FA0[7]->pos.x = D_8031DDC4[7][0] + d * 0.75f;
    D_80095FA0[7]->pos.y = D_8031DDC4[7][1] + d * -0.10000001f;
    D_80095FA0[7]->pos.z = D_8031DDC4[7][2] + d * 0.2f;

    if (D_800903E8 != 0 && gRaceTimeLeft > 20) {
        gRaceTimeLeft = 20;
    }
    if (((gPadInputPressed[gContinuePlayer] & 0x24) && D_80322BE8 == 5) || gRaceTimeLeft == 0) {
        gRaceTimeLeft = 0;
        func_8030CB2C();
        TaskKillClass(0xC100, 0xC100);
        if (gNumPlayers >= 2 && gContinuePlayer <= 0) {
            D_80322C70 = 7;
            gContinuePlayer++;
            return;
        }
        for (i = 0; i < 11; i++) {
            ObjFree(D_80095FA0[i]);
        }
        if (gQualifyMode != 1) {
            SoundPlayInOwnSlot(0x453);
        }
        func_8030DDF8();
        D_80322C70 = 9;
        gContinuePlayer = 0;
        SoundPlay(0x417);
    }
}

/* Draw the track-select screen: the six track pictures (flying in from
 * their angles D_803205D0 while D_80322C64 counts to 30), the unselected
 * ones dimmed, and on screen 10 the frame round the selected one. */
void func_80312878(void)
{
    FeRect r;
    s32 i;
    s32 a; /* the angle, then the image index (one register in retail) */
    s32 palette;
    float dist;

    if (gQualifyMode == 1) {
        return;
    }
    if (D_80322C70 == 10) {
        r.x = 0;
        r.y = 0;
        r.w = 512;
        r.h = 298;
        func_8030F5F8(&r, D_80322C40 + 0x14B00, D_80322C84 + 0x20, 0);
    }
    dist = (30 - D_80322C64) * 20;
    for (i = 0; i < 6; i++) {
        r.x = D_80320510[i * 2];
        r.y = D_80320510[i * 2 + 1];
        if (D_80322C70 != 10) {
            a = D_803205D0[i];
            r.x = r.x + dist * AngleCosLerp(a);
            r.y = r.y + dist * AngleSinLerp(a);
        }
        palette = D_80320558[i]; /* this load order gives retail's givs */
        a = D_80320540[i];
        r.t = 0;
        r.s = D_80320588[i * 3];
        r.w = D_80320588[i * 3 + 1];
        r.h = D_80320588[i * 3 + 2];
        func_8030F754(&r, D_80322BE0 + (a << 8), D_80322CC0 + palette * 2, 0x4900, 150, 126);
        if (i != D_80322BE8) {
            r.w = 150;
            r.h = 126;
            func_8030F5F8(&r, 0, 0, 0x2000);
        }
    }
    if (D_80322C70 == 10) {
        r.w = 164;
        r.h = 4;
        r.s = 0;
        r.t = 0;
        r.x = D_80320510[D_80322BE8 * 2] + 2;
        r.y = D_80320510[D_80322BE8 * 2 + 1] - 3;
        func_8030F754(&r, D_80322C40 + 0x7400, D_80322C84 + 0xE0, 0x900, 148, 4);
        r.h = -2;
        r.y += 126;
        r.t += 3;
        func_8030F754(&r, D_80322C40 + 0x7400, D_80322C84 + 0xE0, 0x900, 148, 4);
        r.h = 144;
        r.s = 236;
        r.w = 5;
        r.t = 0;
        r.y -= 122;
        func_8030F754(&r, D_80322C40, D_80322C84 + 0x100, 0x900, 5, 122);
        r.w = -3;
        r.x += 143;
        r.s += 4;
        func_8030F754(&r, D_80322C40, D_80322C84 + 0x100, 0x900, 5, 122);
    }
}

/* Leaving the shop for the track select: ease the camera and the truck
 * from key 0 to key 2 over 30 frames, then (qualifying) set up the race or
 * go to screen 10. */
void func_80312C70(void)
{
    SceneObject *a;
    SceneObject *b;
    float y;
    float dy;

    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    y = D_80322BEC->pos.y;
    a = D_80095FA0[11];
    b = D_80095FA0[12];
    if (D_80322C64 < 30) {
        func_8030E750(&gCamera->eye, &D_8031E5F4[0], &D_8031E5F4[2], 30);
        func_8030E7FC(gCamera->angle, D_8031E63C[0], D_8031E63C[2], 30);
        func_8030E750(&D_80322BEC->pos, &D_80322C2C, &D_8031E678[1], 30);
        dy = (D_8031E5F4[1].y - D_8031E5F4[0].y) * 0.033333335f;
        a->pos.y += dy;
        b->pos.y += dy;
        D_80322C6C->pos.y += dy;
    }
    D_80322BEC->angle[1] += -0x1000000;
    y = D_80322BEC->pos.y - y;
    D_80322C00[gPlayerTruckPick[gContinuePlayer]] = y;
    D_80322CB4->pos.y += y;
    func_8030DB7C();
    D_80322BF0 = gCamera->angle[1];
    a->angle[1] = gCamera->angle[1];
    b->angle[1] = gCamera->angle[1];
    if (D_80322C64 == 29) {
        func_8030D690(15, 0);
        func_8030DDF8();
        func_8030CB2C();
        if (gQualifyMode == 1) {
            D_80322C70 = 11;
            gPathDirection = gQualifyMode;
            gTrack = D_80090478;
            func_8030DDF8();
            RaceSetupEntrants();
        } else {
            SoundPlayInOwnSlot(0x453);
            D_80322C70 = 10;
        }
        D_80322BE8 = 1;
        D_80322C64 = 30;
        if (D_800903E8 != 0) {
            D_80322B54 = 20;
        } else {
            D_80322B54 = 0;
        }
    }
    D_80322C64++;
    func_80313A6C(190, 358, 1);
}

/* Like func_80312C70 from key 1 to key 2 over 20 frames; in qualifying it
 * also advances the stage track D_80090478, unlocking the bonus tracks
 * (gRaceInputActive bits 0x10000-0x40000) at stages 7-9. */
void func_80312F24(void)
{
    float y;
    s32 limit;

    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    y = D_80322BEC->pos.y;
    if (D_80322C64 < 20) {
        func_8030E750(&gCamera->eye, &D_8031E5F4[1], &D_8031E5F4[2], 20);
        func_8030E7FC(gCamera->angle, D_8031E63C[1], D_8031E63C[2], 20);
        func_8030E750(&D_80322BEC->pos, &D_8031E678[0], &D_8031E678[1], 20);
    }
    y = D_80322BEC->pos.y - y;
    D_80322C00[gPlayerTruckPick[gContinuePlayer]] = y;
    D_80322CB4->pos.y += y;
    func_8030DB7C();
    if (D_80322C64 == 29) {
        func_8030D690(15, 0);
        func_8030DDF8();
        if (gQualifyMode == 1) {
            D_80322C70 = 11;
            gPathDirection = gQualifyMode;
            D_8006D9E4 = 0;
            if (++D_80090478 == 7 && !(gRaceInputActive & 0x10000)) {
                D_8006D9E4 = gQualifyMode;
                gRaceInputActive |= 0x10000;
            }
            if (D_80090478 == 8 && !(gRaceInputActive & 0x20000)) {
                D_8006D9E4 = 2;
                gRaceInputActive |= 0x20000;
            }
            if (D_80090478 == 9 && !(gRaceInputActive & 0x40000)) {
                D_8006D9E4 = 3;
                gRaceInputActive |= 0x40000;
            }
            limit = 5;
            if (gAiDifficulty >= 2) {
                limit = gQualifyStage + 5;
            }
            if (D_80090478 > limit) {
                D_80090478 = 0;
                gQualifyStage++;
            }
            gTrack = D_80090478;
            func_8030DDF8();
            RaceSetupEntrants();
        } else {
            D_80322C70 = 10;
        }
        D_80322BE8 = 1;
        D_80322C64 = 30;
        if (D_800903E8 != 0) {
            D_80322B54 = 20;
        } else {
            D_80322B54 = 0;
        }
    }
    D_80322C64++;
}

/* Move the track-select cursor round the 2x3 grid (rows 0-2 left, 3-5
 * right; 5 - n is the cell beside n). */
void func_8031324C(void)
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
        sel = D_80322BE8;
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
        if (sel != D_80322BE8) {
            D_80322BE8 = sel;
            SoundPlay(0x432);
        }
    }
}

/* Track select: with D_800903E8 set, put the cursor on the row of gTrack;
 * else move the cursor (both of input bits 0x220000 held, once
 * D_80322B54 has run out, pick a random row). Button combinations unlock
 * the bonus tracks; A/Start or the timer picks gTrack (button 0x100 swaps
 * in an unlocked bonus track) and sets up the race. */
void func_80313398(void)
{
    s32 i;
    s32 buttons;
    s32 pressed;
    s32 track;

    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    D_80322BEC->angle[1] += -0x1000000;
    func_8030DB7C();
    if (D_800903E8 != 0) {
        gRaceTimeLeft = 0;
        i = 0;
        while (D_803204F8[i] != gTrack && i < 5) {
            i++;
        }        D_80322BE8 = i;
    } else {
        func_8031324C();
        if (D_80322B54 <= 0 && (gPadInput[0] & 0x220000) == 0x220000) {
            gRaceTimeLeft = 0;
            D_80322BE8 = RandUpTo(5);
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
    if (D_80322B54 > 0) {
        D_80322B54 -= gFrameTicks;
    }
    if ((gPadInputPressed[0] & 0x20) || (gRaceTimeLeft == 0 && D_80322B54 <= 0)
        || ((gPadInputPressed[1] & 0x20) && gNumPlayers == 2)) {
        track = D_803204F8[D_80322BE8];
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
        func_8030DDF8();
        D_80322C64 = 30;
        D_80322C70++;
        RaceSetupEntrants();
    }
    func_80313B80();
    func_80313A6C(190, 358, 1);
}

/* PREPARE TO RACE: ease the camera from key 2 to key 3 over 48 frames,
 * then show the track name; after 100 frames leave the front end. */
void func_80313704(void)
{
    float y0;
    s32 x;

    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    y0 = D_80322BEC->pos.y;
    if (D_80322B54 < 48) {
        func_8030E750(&gCamera->eye, &D_8031E5F4[2], &D_8031E5F4[3], 48);
        func_8030E7FC(gCamera->angle, D_8031E63C[2], D_8031E63C[3], 48);
    }
    D_80322BEC->angle[1] += -0x1000000;
    D_80322C00[gPlayerTruckPick[gContinuePlayer]] = D_80322BEC->pos.y - y0;
    D_80322CB4->pos.y += D_80322C00[gPlayerTruckPick[gContinuePlayer]];
    func_8030DB7C();
    if (D_80322B54 >= 100) {
        D_80322B5C = 0;
        func_8030DDF8();
        gContinuePlayer = 0;
        if (gLinkDisabled != 0) {
            D_80322C70 = 16;
            GfxFullScreenQuad();
        } else {
            D_80322C70++;
        }
    } else {
        D_80322B54++;
    }
    if (D_80322B54 >= 15) {
        if (gLinkDisabled == 0) {
            if (D_80322B54 == 15) {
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
            x = TextMeasure(D_80082754[gTrack + 1]);
            x -= TextMeasure(D_80082754[0]);
            x >>= 1;
            x += 256;
            TextDraw(x, 52, D_80082754[0]);
            gTextFlags |= 2;
            TextDraw(x, 52, D_80082754[gTrack + 1]);
            gTextFlags &= ~2;
        }
    }
    if (D_80322C64 > 0) {
        D_80322C64--;
    }
}

/* Count frames while turning the truck. */
void func_803139FC(void)
{
    D_80322B54++;
    func_8030D6DC(gPlayerTruckPick[gContinuePlayer]);
    D_80322BEC->angle[1] += -0x1000000;
    func_8030DB7C();
}

void func_80313A64(void)
{
}

/* The player label at the foot of the screen: PLAYER 1/2 in two-player
 * games (mode 0 or 2), B-MAIN MENU in mode 1 (or mode 0 for one player). */
void func_80313A6C(s32 x, s32 y, s32 mode)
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
void func_80313B80(void)
{
    switch (D_80322C70) {
    case 1:
        if (gPadInputPressed[gContinuePlayer] & 0x10000) {
            gRaceTimeLeft = 0;
            func_80311030();
        }
        break;
    case 3:
        if (gPadInputPressed[gContinuePlayer] & 0x10000) {
            gRaceTimeLeft = 0;
            func_80311030();
        }
        break;
    case 10:
        if ((gPadInputPressed[0] & 0x10000) || (gNumPlayers == 2 && (gPadInputPressed[1] & 0x10000))) {
            gRaceTimeLeft = 0;
            func_80311030();
        }
        break;
    }
}
