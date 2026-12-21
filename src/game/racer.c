/* Object, model and sprite drawing; racer input, nitro and physics
 * (0x80011BD0-0x80028460).
 * One retail object: a pad word follows it. */
/* module: 0x80011BD0 0x80028460 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80087510 */
#include "offroad_camera.h"
#include "offroad_projection.h"
#include "offroad_draw.h"
#include "offroad_types.h"
#include "offroad_scheduler_matching.h"
#include "offroad_object.h"
#include "offroad_scene.h"
#include "offroad_model_geometry.h"
#include "offroad_gfx.h"
#include "offroad_names.h"
#include "offroad_os.h"
#include "offroad_sound.h"
#include "offroad_race.h"
#include "offroad_racer.h"
#include "offroad_track.h"
#include "offroad_dma_matching.h"
#include "offroad_collision.h"

typedef struct {
    s32 key;
    float dist;
} SortEntry;
typedef struct OffroadWheelModel {
    float headerValue;
    u32 reserved04[6];
    OffroadModelLodRecord lods[OFFROAD_SUBMESH_LOD_COUNT];
} OffroadWheelModel;

extern float gModelViewMtx[3][4];
extern float gBillboardMtx[3][4];
extern float gEyeObjSpace[3];
extern u8 gDrawAlpha;
extern s32 gDrawModelRadius;
extern float gFocalLength;
extern s32 gCameraTrackDist[];
extern s32 gTrackHalfLength;
extern s32 gTrackLengthNeg;
extern s32 gTrackLenNegHalf;
extern s32 gPathWrapLength;
extern s32 gObjLod;
extern SceneModel *gObjLodModel;
extern s32 gObjDrawExtraPart;
extern s32 gObjDrawExtraPartCur;
extern u32 gObjNearDrawMask;
extern float *gBspVerts;
extern s32 *gTruckWheelVerts[];
extern s32 gWheelEulerAngles[2];
extern s32 gFrontWheelDrawFlag;
extern s32 gRearWheelDrawFlag;
extern float gSortGridPoints[27][3];
extern SortEntry gSortGridOrder[27];
extern s32 gWheelDrawn[4];
extern RacerBody *gDrawObj;
extern void GfxBuildBillboardMtx(void);
extern void MtxMulRot33(float (*)[4], float (*)[4], float (*)[4]);
extern float *gModelViewMtxPtr;
extern s32 gBspStack[];
extern DrawBspNode *gBspLeafList[];
extern OffroadProjectedRecord gSubXformVerts[]; /* the face renderers take it as DrawVertex records / words */
extern u8 gPrimColorR;
extern u8 gPrimColorG;
extern u8 gPrimColorB;
extern void GfxDrawFlatQuad();
extern void GfxDrawSpriteCI8(DrawBlit *);
extern u16 gDefaultQuadColor;
extern s32 GfxBeginList(void);
extern void guFrustumF(float mf[4][4], float l, float r, float b, float t, float n, float f, float scale);
extern void guMtxF2L(float mf[4][4], Mtx *m);
extern void guMtxIdent(Mtx *m);
extern volatile s32 gGfxBufferIndex;
extern s32 gGfxFrameUnusedA; /* write-only: set to -1 here, never read */
extern s32 gGfxFrameUnusedB; /* write-only: set to -1 here, never read */
extern u8 gVtxBuffers[][0x19000]; /* byte areas, one per graphics buffer: GfxBeginFrame casts the start to gVtxHead's Vtx * */
extern s32 gTexFilterSetting;
extern s32 gDitherSetting;
extern u32 gTexFilterModes[];
extern u32 gDitherModes[];
extern float gProjMtxF[4][4];
extern Mtx gProjMtx;
extern Mtx gIdentityMtx;
extern Gfx gDlInitFullScreen[];
extern Gfx gDlInitTopHalf[];
extern Gfx gDlInitBottomHalf[];
extern Gfx gDlClearFrame[];
extern Gfx gDlCopyBottomHalf[];
extern Gfx gDlClearFrame2[];
extern Gfx gDlCopyTopHalf[];
extern double fabs(double);
extern u32 gSkyAssetIds[];
extern u32 gSkyAssetDescs[];
extern DrawRgb8 gSkyPrimColors[];
extern u32 gSkyTexture;
extern u32 gSkyPalette;
extern DrawBlit gSkyQuads[];
extern u32 gSkyFillColors[];
extern float gSkyPitchScale;
/* The body's slot (0x08) and prevSlot (0x10) words hold object pointers
 * here: ObjFindNearestAt stores the nearest cell object into prevSlot, and
 * the previous one is kept in slot. They are read through pointer casts. */

extern s32 ObjFindNearestAt(float x, float z, s32 *key, struct SceneObject **out, s32 unused, s32 slot);
extern RacerParams *gCurRacerParams;
extern RacerWheel *gCurWheel;
extern float gRearPitchGain;
extern RacerVec3 gWheel0WorldPos, gWheel1WorldPos, gWheelPos2, gWheelPos3, gBodyScratchVec;
extern s32 BodyAngleStep(u32, float, RacerBody *, float);
extern volatile RacerControls gPadControls[];
extern s32 gPrevGear;
extern RaceLinkPacket *gLinkPackets;
extern s32 gLocalRaceStarted;
extern s32 gTimeUpLocal;
extern s32 gRaceTimeUp;
extern u32 gRandIndex;
extern s32 gLinkSlot;
extern u32 gLinkSyncTimeLeft;
extern s32 gLinkPlayerCount, gNumHumanRacers, gHudRacerCount;
extern u32 gLow16Mask;
extern s32 gRaceEndReady, gTimeUpAll;
extern void PlayerUpdateInput(s32);
extern void LinkSendStub(void);
extern void RaceEndCountdownTask(void);
extern s32 gModeChangeCode; /* write-only: set to 0/4/6/8 on game-state changes, never read */
extern void ClockStop(void);
extern void HudJoinNowStep(void), DemoExitTask(void), LinkStubTask(void);
extern float gLinkSteerBase;
extern float FloatRecipSafe(float);
extern float RacerDriveRatioAddTopSpeed(Racer *, float);
extern RacerVec3 *gPathEdgeA;
extern RacerVec3 *gPathEdgeB;
extern s32 AngleAtan2(float, float);
extern void CameraPickMode0Task(void);
extern void CameraPickMode2Task(void);
extern void CameraPickMode1Task(void);
extern float RacerTrackHeadingDiff(Racer *);
extern void CameraMode4Task(void);
extern float gFltMaxFlip;
extern float RandSigned(void);
extern void RacerCrashPhysics(Racer *), CameraMode1Task(void);
extern float gFltMaxRoll;
extern void RacerSyncBody(Racer *, RacerBody *);
extern void WheelFindGround(RacerWheel *);
extern float gIdleRpm;
extern float gFltMaxPreRace;
extern float gPreRaceRpmDelta;
extern RacerVec3 gRacerForce;
extern s32 gFrontWheelsDown;
extern float gPhysScratch;
extern s32 gWheelsDown;
extern float gWheel1GripLoad;
extern float gWheel2GripLoad;
extern float gFrontAxleBaseLoad;
extern s32 gRearWheelsDownPrev;
extern RacerVec3 gLocalVel;
extern float gWheel3Load;
extern float gRearWheelsDownRecip;
extern float gPhysSin;
extern float gWheel0GripLoad;
extern float gPhysCos;
extern RacerWheel *gCurWheelPair;
extern float gInvContacts;
extern float gWheelForce3;
extern float gFrontAxleForce;
extern float gRearAxleForce;
extern float gWheelLoad2;
extern float gWheelLoad1;
extern RacerVec3 gBodyTorque;
extern s32 gPrevFrontContacts;
extern float gPhysicsStep;
extern s32 gPhysicsSubsteps;
extern float gInvFrontContacts;
extern s32 gPrevContacts;
extern s32 gRearContacts;
extern float gTotalAxleForce;
extern float gTotalWheelLoad;
extern float gWheelLoad0;
extern s32 RacerMoveCollide(Racer *);
extern s32 RacerMoveCollideTrack(Racer *);
extern void RacerStartNitro(Racer *);
extern float RacerTopSpeed(Racer *);
extern float RacerRpmPerSpeed(Racer *);
extern void RacerStartSpinOut(Racer *, s32);
extern void ParticleSpawnRandom(Racer *, s32);
extern void RacerUpdateWheelObj(Racer *);
extern void RacerRumblePulse(Racer *);
extern float sqrtf(float);
extern RacerVec3 gSurfaceGrip[];
extern const RacerVec3 gSurfaceGripTyreAdj[];
extern s32 gBitCount2[];
extern float gGearTorqueScale[];
extern float gEngineTorqueCurve[];
extern float gRpmBrakeCurve[];
extern s32 gCrashImpactSounds[];
extern s32 gSpinOutSound;
extern s32 gLandThudSounds[];
extern float gFltMaxDrive;
extern float gAxleRollDrag;
extern float gFrontAxleLoad;
extern float gRearAxleLoad;
extern float gFrontWheelLoad0;
extern float gFrontWheelLoad1;
extern float gRearWheelLoad0;
extern float gRearWheelLoad1;
extern float gAxleGrip;
extern float gAxleGripPeak;
extern float gAxleGripSlide;
extern float gGripSum;
extern float gSteerRadians;
extern RacerVec3 gAxleForce;
extern RacerVec3 gCorneringForce;
extern float gEngineTorque;
extern float gDriveTorque;
extern float gRpmWork;
extern float gFrontBrakeTorque;
extern float gRearBrakeTorque;
extern float gTurnRadius;
extern float gTurnCurvature;
extern float gLateralAccel;
extern float gSideDragForce;
extern float gFwdDragForce;
extern float gFwdDragSum;
extern float gLongAccelBias;
extern float gYawDelta;
extern s32 gSlopeEulerAngles[3];
extern float gPathBoostSpeed;
extern float gTotalLoadRecip;
extern float gWheelSink3;
extern RacerVec3 gAvgWheelNormal;
extern float gUphillFactor;
extern TrackPath *gCurPath;
extern float gWheelSink0;
extern float gWheelSink1;
extern float gWheelSink2;
extern RacerVec3 gPathBoostVel;
extern void RacerStartRoll(Racer *, s32, s32);
extern void RacerDetachWheelObj(Racer *);
extern void RacerPhysicsDrive(Racer *);
extern float gFltMaxCrash;
extern float gCrashEngineTorque;
extern float gCrashDriveTorque;
extern float gCrashWheelRpm;
extern float gCrashFrontBrake;
extern float gCrashRearBrake;
extern float gCrashAngleDelta;

/* Object render loop (5,056 bytes): depth key, distance fade, screen
 * culling, level of detail, model matrix, vertex transform and the face
 * renderers, with a 27-entry part sort. Matching notes:
 * - `depth = y; }` closes the far arm on one line: a separate `}` line
 *   puts a -g line label between the mfc1 and the join label, so gas
 *   emits the mfc1 hazard nop before the join and the near arm's j skips
 *   it; retail's j lands on the nop.
 * - The object loop and the outer sort loop are written with labels, so
 *   loop.c does not see them (retail hoists nothing out of either).
 * - The other gotos keep retail's block order (out-of-line arms such as
 *   test10/test2000/mul and shared tails); an if/else form of the
 *   mode-0x2008 arm changes about 800 words.
 * - One counter `i` serves every loop (transform, common call, faces,
 *   27-entry transform, sort inner, final draw loop). Because it is also
 *   the final loop's counter it outlives k, so CSE keeps i (not k) in the
 *   sort's entry test. With the outer sort loop not a loop.c loop, i's
 *   weighted refs fall to 43, below face's allocation priority, so face
 *   gets s0 and i s1 as in retail.
 * - n is the generic int temporary: track delta, sort-key swap and the
 *   next-object link (stored as s32, as the sort keys hold part pointers);
 *   its shared allocno gives the link retail's a2.
 * - Depth key: obj->pos.x and the squared-term temporaries share w, the sum is
 *   accumulated in y; the fade is `y = z - 42566.4f; y /= 4729.6f;`.
 * - `z = gModelViewMtx[2][3] = expr;` gives retail's mov.s;
 *   `v = gObjDrawExtraPart; if (flags & 0x20000000) v = 0;` gives sltiu/negu/and.
 * - Chained vertex stores `dst[3] = dst[0] = ...`; gXformCursor and
 *   gXformSrcCursor are stored as one XformCursor pair (retail: one base,
 *   in-struct stores); the dist slot is read through t[1] (a giv)
 *   and the key slot through p.
 * - Every object is read through RacerBody (the SceneObject head); the
 *   members past 0x60 are read only on the truck body paths. partModel is the
 *   model ObjDrawPlaneCulledPart draws at chassisPos/chassisAngle.
 * - Level of detail: a model holds three 0x14-byte LOD records from 0x1C
 *   (OffroadModelSubmesh), so `model + 0x14` / `+ 0x28` make SceneModel's
 *   lastVert..faces read LOD 1 or 2. */

#ifndef NULL
#define NULL 0
#endif

/* Draw every object in the sorted object list: depth key, distance fade,
 * screen culling, level of detail, model matrix, vertex transform and the
 * face renderers. */
void ObjDrawAll(void)
{
    float r;
    s32 n;
    s32 tmp;
    float ez2;
    float ez;
    float px;
    float py;
    float pz;
    RacerBody *obj;
    SceneModel *model;
    float *slot;
    float x;
    float y;
    float z;
    float u;
    float w;
    float s;
    float d;
    float a;
    float b;
    float c;
    u32 mode;
    s32 level;
    float *src;
    s32 *dst;
    s32 depth;
    s32 adjust;
    u32 flags;
    s32 i;
    s32 k;
    float *p;
    float *q;
    SortEntry *entry;
    SortEntry *t;
    s32 *key;
    s32 *faces;
    s32 *face;
    float *m;

    if (gScreenBlanked != 0) {
        return;
    }
    GfxBuildBillboardMtx();
    obj = (RacerBody *)gObjActiveList;
    if (obj == NULL) {
        return;
    }
top:
    {
        flags = obj->flags;
        if (flags & 0xC) {
            goto far;
        }
        if (flags & 2) {
            gModelViewMtx[0][3] = obj->pos.x;
            gModelViewMtx[1][3] = obj->pos.z;
            gModelViewMtx[2][3] = obj->pos.z;
            z = obj->pos.z;
            depth = z;
        } else {
        far:
            w = obj->pos.x;
            y = obj->pos.y;
            z = obj->pos.z;
            u = gCamera->mtx[0][0] * w + gCamera->mtx[0][1] * y + gCamera->mtx[0][2] * z + gCamera->mtx[0][3];
            gModelViewMtx[0][3] = u;
            b = gCamera->mtx[1][0] * w + gCamera->mtx[1][1] * y + gCamera->mtx[1][2] * z + gCamera->mtx[1][3];
            gModelViewMtx[1][3] = b;
            z = gModelViewMtx[2][3] = gCamera->mtx[2][0] * w + gCamera->mtx[2][1] * y + gCamera->mtx[2][2] * z + gCamera->mtx[2][3];
            y = u * 0.03125f;
            y *= y;
            w = z * 0.03125f;
            w *= w;
            y += w;
            w = b * 0.03125f;
            w *= w;
            y += w;
            if (z < 0.0f) {
                y = -y;
            }
            depth = y; }
        model = obj->model;
        obj->viewDepth[gViewIndex] = depth;
        gDrawAlpha = 0xFF;
        if (!(obj->flags & 0x2000)) {
            if ((obj->alpha & 0x60000000) == 0x60000000) {
                gDrawAlpha = obj->alpha;
            } else if (z >= 47296.0f) {
                gDrawAlpha = 0;
            } else if (z > 42566.4f) {
                y = z - 42566.4f;
                y /= 4729.6f;
                gDrawAlpha = 255.0f - y * 255.0f;
            }
        }
        y = model->radius;
        gDrawModelRadius = y;
        if (!(z - y >= 47296.0f)) {
            z += y;
            if (!(z < 0.0f)) {
                if (!(z < 1.0f)) {
                    z = gFocalLength / z;
                    y *= z;
                    w = gModelViewMtx[0][3] * z;
                    if (w + y < -256.0f) {
                        goto skip;
                    }
                    if (w - y > 256.0f) {
                        goto skip;
                    }
                    w = gModelViewMtx[1][3] * z;
                    if (w + y < -200.0f) {
                        goto skip;
                    }
                    if (w - y > 200.0f) {
                        goto skip;
                    }
                }
                level = 0;
                if (obj->flags & 0x20) {
                    n = obj->progress;
                    n -= gCameraTrackDist[gViewIndex];
                    if (gWindowForward[gViewIndex] == gPathDirection) {
                        adjust = 0;
                        if (gTrackHalfLength < n) {
                            adjust = gTrackLengthNeg;
                        }
                        if (n <= gTrackLenNegHalf) {
                            adjust = gPathWrapLength;
                        }
                        n += adjust;
                        obj->cameraDelta = n;
                        if (obj->flags & 0x2080) {
                            if (obj->flags & 0x2000) {
                                if (n >= 0x1000) {
                                    if (n < 0x2400) {
                                        level = 1;
                                        model = (SceneModel *)((u8 *)model + 0x14);
                                    } else {
                                        level = 2;
                                        model = (SceneModel *)((u8 *)model + 0x28);
                                    }
                                }
                            } else if (n >= 0x2C00) {
                                if (!(obj->flags & 0x40) || n < 0x3400) {
                                    level = 1;
                                    model = (SceneModel *)((u8 *)model + 0x14);
                                } else {
                                    level = 2;
                                    model = (SceneModel *)((u8 *)model + 0x28);
                                }
                            }
                        } else if (n >= 0x1C00) {
                            if (!(obj->flags & 0x40) || n < 0x2400) {
                                level = 1;
                                model = (SceneModel *)((u8 *)model + 0x14);
                            } else {
                                level = 2;
                                model = (SceneModel *)((u8 *)model + 0x28);
                            }
                        }
                    }
                }
                gObjLod = level;
                gObjLodModel = model;
                level = gObjDrawExtraPart;
                if (obj->flags & 0x20000000) {
                    level = 0;
                }
                gObjDrawExtraPartCur = level;
                mode = obj->flags;
                if (!(mode & 4)) {
                    if (!(mode & 2)) {
                        if (!(mode & 0x2008)) {
                            if (mode & 1) {
                                goto cam;
                            }
                            if (mode & 0x10) {
                                s = AngleSinCosLerp(obj->angle[1], &c);
                                d = -s;
                                gModelViewMtx[0][0] = gCamera->mtx[0][0] * c + gCamera->mtx[0][2] * d;
                                gModelViewMtx[0][1] = gCamera->mtx[0][1];
                                gModelViewMtx[0][2] = gCamera->mtx[0][0] * s + gCamera->mtx[0][2] * c;
                                gModelViewMtx[1][0] = gCamera->mtx[1][0] * c + gCamera->mtx[1][2] * d;
                                gModelViewMtx[1][1] = gCamera->mtx[1][1];
                                gModelViewMtx[1][2] = gCamera->mtx[1][0] * s + gCamera->mtx[1][2] * c;
                                gModelViewMtx[2][0] = gCamera->mtx[2][0] * c + gCamera->mtx[2][2] * d;
                                gModelViewMtx[2][1] = gCamera->mtx[2][1];
                                gModelViewMtx[2][2] = gCamera->mtx[2][0] * s + gCamera->mtx[2][2] * c;
                            } else {
                                MtxMulEuler(obj->angle, (MtxF34 *)gCamera->mtx, (MtxF34 *)gModelViewMtx); /* 3x4 row arrays */
                            }
                        } else {
                            goto test2000;
                        test10:
                            if (mode & 0x10) {
                                MtxSetRotY(obj->angle[1], gObjRotMtx[0]);
                                c = gObjRotMtx[0][0];
                                d = gObjRotMtx[2][0];
                                s = gObjRotMtx[0][2];
                                gModelViewMtx[0][0] = gCamera->mtx[0][0] * c + gCamera->mtx[0][2] * d;
                                gModelViewMtx[0][1] = gCamera->mtx[0][1];
                                gModelViewMtx[0][2] = gCamera->mtx[0][0] * s + gCamera->mtx[0][2] * c;
                                gModelViewMtx[1][0] = gCamera->mtx[1][0] * c + gCamera->mtx[1][2] * d;
                                gModelViewMtx[1][1] = gCamera->mtx[1][1];
                                gModelViewMtx[1][2] = gCamera->mtx[1][0] * s + gCamera->mtx[1][2] * c;
                                gModelViewMtx[2][0] = gCamera->mtx[2][0] * c + gCamera->mtx[2][2] * d;
                                gModelViewMtx[2][1] = gCamera->mtx[2][1];
                                gModelViewMtx[2][2] = gCamera->mtx[2][0] * s + gCamera->mtx[2][2] * c;
                                goto common;
                            }
                            goto mul;
                        test2000:
                            if (mode & 0x2000) {
                                slot = gObjSlotRotMtx[OBJ_TAG_HI(obj)];
                                if (slot != NULL) {
                                    gObjSlotRotMtx[OBJ_TAG_HI(obj)] = NULL;
                                    gObjRotMtx[0][0] = slot[0];
                                    gObjRotMtx[0][1] = slot[1];
                                    gObjRotMtx[0][2] = slot[2];
                                    gObjRotMtx[0][3] = slot[3];
                                    gObjRotMtx[1][0] = slot[4];
                                    gObjRotMtx[1][1] = slot[5];
                                    gObjRotMtx[1][2] = slot[6];
                                    gObjRotMtx[1][3] = slot[7];
                                    gObjRotMtx[2][0] = slot[8];
                                    gObjRotMtx[2][1] = slot[9];
                                    gObjRotMtx[2][2] = slot[10];
                                    gObjRotMtx[2][3] = slot[11];
                                } else {
                                mul:
                                    MtxEuler(obj->angle, gObjRotMtx);
                                }
                                MtxMulRot33(gCamera->mtx, gObjRotMtx, gModelViewMtx);
                                goto common;
                            }
                            if (!(mode & 1)) {
                                goto test10;
                            }
                        cam:
                            gModelViewMtx[0][0] = gCamera->mtx[0][0];
                            gModelViewMtx[0][1] = gCamera->mtx[0][1];
                            gModelViewMtx[0][2] = gCamera->mtx[0][2];
                            gModelViewMtx[1][0] = gCamera->mtx[1][0];
                            gModelViewMtx[1][1] = gCamera->mtx[1][1];
                            gModelViewMtx[1][2] = gCamera->mtx[1][2];
                            gModelViewMtx[2][0] = gCamera->mtx[2][0];
                            gModelViewMtx[2][1] = gCamera->mtx[2][1];
                            gModelViewMtx[2][2] = gCamera->mtx[2][2];
                        }
                    } else if (!(mode & 1)) {
                        MtxEulerTrans(obj->angle, &obj->pos.x, gModelViewMtx);
                    } else {
                        x = obj->pos.x;
                        s = obj->pos.y;
                        i = model->lastVert;
                        d = 0.75f;
                        src = model->verts;
                        dst = gXformVerts;
                        c = 0.0f;
                        goto transform;
                    }
                } else {
                    gModelViewMtx[0][0] = gBillboardMtx[0][0];
                    gModelViewMtx[0][1] = gBillboardMtx[0][1];
                    gModelViewMtx[0][2] = gBillboardMtx[0][2];
                    gModelViewMtx[1][0] = gBillboardMtx[1][0];
                    gModelViewMtx[1][1] = gBillboardMtx[1][1];
                    gModelViewMtx[1][2] = gBillboardMtx[1][2];
                    gModelViewMtx[2][0] = gBillboardMtx[2][0];
                    gModelViewMtx[2][1] = gBillboardMtx[2][1];
                    gModelViewMtx[2][2] = gBillboardMtx[2][2];
                    dst = gXformVerts;
                    if (!(obj->flags & 2)) {
                        c = gModelViewMtx[2][3];
                        if ((obj->flags & gObjNearDrawMask) != gObjNearDrawMask && gModelViewMtx[2][3] < 640.0f) {
                            goto skip;
                        }
                        src = model->verts;
                        VecTransformProject(gModelViewMtx, &src, 3, (OffroadProjectedRecord **)&dst);
                    } else {
                        a = gFocalLength / gModelViewMtx[2][3];
                        c = gModelViewMtx[2][3];
                        d = a - 0.45f;
                        d *= 0.6f;
                        d += 0.45f;
                        i = model->lastVert;
                        src = model->verts;
                        x = gModelViewMtx[0][3] * a;
                        s = gModelViewMtx[1][3] * a;
                    transform:
                        for (; i >= 0; i--) {
                            dst[3] = dst[0] = d * src[0] + x;
                            dst[1] = dst[4] = d * src[1] + s;
                            dst[2] = src[2] + c;
                            src += 3;
                            dst += 6;
                        }
                    }
                    goto done;
                }
            common:
                i = model->lastVert;
                src = model->verts;
                dst = gXformVerts;
                VecTransformProject(gModelViewMtx, &src, i, (OffroadProjectedRecord **)&dst);
            done:
                ((XformCursor *)&gXformCursor)->src = src;
                ((XformCursor *)&gXformCursor)->dst = (OffroadProjectedRecord *)dst;
                if (obj->flags & 0x2008) {
                    goto big;
                }
            draw:
                if (model->lastVert < 32) {
                    GfxDrawMesh((SceneObject *)obj, model, (DrawVertex *)gXformVerts);
                } else {
                    face = model->faces;
                    for (i = model->lastFace; i >= 0; i--) {
                        GfxDrawFace((SceneObject *)obj, (DrawFace *)face, gXformVerts);
                        face += 6;
                    }
                }
                goto skip;
            eye:
                x = gCamera->eye.x - obj->pos.x;
                ez = gCamera->eye.z - obj->pos.z;
                s = gCamera->eye.y - obj->pos.y;
                c = ez;
                if (obj->flags & 1) {
                    gEyeObjSpace[0] = x;
                    gEyeObjSpace[1] = s;
                    gEyeObjSpace[2] = ez;
                } else {
                    gEyeObjSpace[0] = x * gObjRotMtx[0][0] + s * gObjRotMtx[1][0] + ez * gObjRotMtx[2][0];
                    gEyeObjSpace[1] = x * gObjRotMtx[0][1] + s * gObjRotMtx[1][1] + ez * gObjRotMtx[2][1];
                    gEyeObjSpace[2] = x * gObjRotMtx[0][2] + s * gObjRotMtx[1][2] + ez * gObjRotMtx[2][2];
                }
                ModelDrawBsp(obj, model->faces);
                goto skip;
            wheels:
                gWheelEulerAngles[0] = obj->frontSpin;
                if (obj->flags & 0x800000) {
                    if (gObjLod == 2) {
                        goto wheels0;
                    }
                        gWheelEulerAngles[1] = obj->steerAngle;
                        MtxEuler(gWheelEulerAngles, gFrontWheelMtx);
                        ObjXformWheelFull(obj->frontZ, &obj->wheel[0], gFrontWheelMtx, obj, gModelViewMtx);
                        ObjXformWheelFull(obj->frontZ, &obj->wheel[1], gFrontWheelMtx, obj, gModelViewMtx);
                        gWheelEulerAngles[0] = obj->rearSpin;
                        gWheelEulerAngles[1] = 0;
                        MtxEuler(gWheelEulerAngles, gRearWheelMtx);
                        ObjXformWheelFull(obj->rearZ, &obj->wheel[2], gRearWheelMtx, obj, gModelViewMtx);
                        ObjXformWheelFull(obj->rearZ, &obj->wheel[3], gRearWheelMtx, obj, gModelViewMtx);
                    goto draw;
                }
                if (gObjLod != 0) {
                    goto draw;
                }
            wheels0:
                    gWheelEulerAngles[1] = 0;
                    MtxEuler(gWheelEulerAngles, gFrontWheelMtx);
                    ObjXformWheelQuad(obj->frontZ, &obj->wheel[0], gFrontWheelMtx, obj, gModelViewMtx);
                    ObjXformWheelQuad(obj->frontZ, &obj->wheel[1], gFrontWheelMtx, obj, gModelViewMtx);
                    gWheelEulerAngles[0] = obj->rearSpin;
                    MtxEuler(gWheelEulerAngles, gRearWheelMtx);
                    ObjXformWheelQuad(obj->rearZ, &obj->wheel[2], gRearWheelMtx, obj, gModelViewMtx);
                    ObjXformWheelQuad(obj->rearZ, &obj->wheel[3], gRearWheelMtx, obj, gModelViewMtx);
                goto draw;
            big:
                gBspVerts = model->verts;
                if (!(obj->flags & 0x2000)) {
                    goto eye;
                }
                if (gObjDrawExtraPartCur != 0) {
                    MtxEulerTrans(obj->chassisAngle, &obj->chassisPos.x, gCullPartMtx);
                    ObjDrawPlaneCulledPart((SceneObject *)obj, obj->partModel);
                }
                if (obj->flags & 0x800000) {
                    goto wheels;
                }
                if (gObjLod == 2) {
                    goto draw;
                }
                x = gCamera->eye.x - obj->pos.x;
                s = gCamera->eye.y - obj->pos.y;
                ez2 = gCamera->eye.z - obj->pos.z;
                c = ez2;
                gEyeObjSpace[0] = x * gObjRotMtx[0][0] + s * gObjRotMtx[1][0] + ez2 * gObjRotMtx[2][0];
                gEyeObjSpace[1] = x * gObjRotMtx[0][1] + s * gObjRotMtx[1][1] + ez2 * gObjRotMtx[2][1];
                gEyeObjSpace[2] = x * gObjRotMtx[0][2] + s * gObjRotMtx[1][2] + ez2 * gObjRotMtx[2][2];
                if (gObjLod == 0) {
                    dst = gTruckWheelVerts[obj->kind];
                    if (dst != NULL) {
                        ObjXformVertsOffsetY(obj->wheel[0].y - *obj->dims, (float (*)[3])obj->model->verts, &dst, obj);
                        ObjXformVertsOffsetY(obj->wheel[1].y - *obj->dims, (float (*)[3])obj->model->verts, &dst, obj);
                        ObjXformVertsOffsetY(obj->wheel[2].y - *obj->dims, (float (*)[3])obj->model->verts, &dst, obj);
                        ObjXformVertsOffsetY(obj->wheel[3].y - *obj->dims, (float (*)[3])obj->model->verts, &dst, obj);
                    }
                }
                gWheelEulerAngles[0] = obj->frontSpin;
                gWheelEulerAngles[1] = obj->steerAngle;
                MtxEuler(gWheelEulerAngles, gFrontWheelMtx);
                gWheelEulerAngles[0] = obj->rearSpin;
                gWheelEulerAngles[1] = 0;
                MtxEuler(gWheelEulerAngles, gRearWheelMtx);
                if (obj->flags & gObjFlagPersistent) {
                    gFrontWheelDrawFlag = (obj->flags >> 20) & 2;
                    gRearWheelDrawFlag = (obj->flags >> 19) & 2;
                }
                i = 26;
                p = gSortGridPoints[0];
                dst = (s32 *)gSortGridOrder;
                m = gModelViewMtx[0];
                q = p + 2;
                for (; i >= 0; i--) {
                    px = *p;
                    py = q[-1];
                    pz = *q;
                    w = px * m[0] + py * m[1] + pz * m[2] + m[3];
                    y = px * m[4] + py * m[5] + pz * m[6] + m[7];
                    z = px * m[8] + py * m[9] + pz * m[10] + m[11];
                    q += 3;
                    p += 3;
                    *dst = i;
                    dst++;
                    *(float *)dst = w * w + y * y + z * z;
                    dst++;
                }
                gWheelDrawn[0] = 0;
                gWheelDrawn[1] = 0;
                gWheelDrawn[2] = 0;
                gWheelDrawn[3] = 0;
                faces = model->faces;
                k = 25;
                dst = (s32 *)gSortGridOrder;
            sort:
                {
                    t = (SortEntry *)dst + k;
                    p = (float *)&t[1].key;
                    for (i = k; i >= 0; i--) {
                        y = t[1].dist;
                        r = ((SortEntry *)dst)->dist;
                        if (!(y <= r)) {
                            n = *(s32 *)p;
                            tmp = dst[0];
                            dst[0] = n;
                            *(s32 *)p = tmp;
                            ((SortEntry *)dst)->dist = y;
                            t[1].dist = r;
                        }
                        t--;
                        p -= 2;
                    }
                    *dst = faces[*dst];
                    dst += 2;
                }
                if (--k >= 0) {
                    goto sort;
                }
                *dst = faces[*dst];
                gDrawObj = obj;
                i = 0;
                entry = gSortGridOrder;
                for (; i < 27; i++) {
                    if (entry->key != 0) {
                        ModelDrawBsp(obj, (void *)entry->key);
                    }
                    entry++;
                }
            }
        }
    skip:
        n = (s32)obj->next;
        obj->next = obj->link;
        obj = (RacerBody *)n;
    }
    if (obj != NULL) {
        goto top;
    }
}

/* Build gBillboardMtx for the current view: the camera matrix rows with their
   x and z columns rotated by the view's cached yaw sine/cosine. */
void GfxBuildBillboardMtx(void) {
    int index = gViewIndex;
    Camera *camera = gCamera;
    float *yawCos = &gCameraYawCos[index];
    float *yawSin = &gCameraYawSin[index];
    gBillboardMtx[0][0] = camera->mtx[0][0] * *yawCos - camera->mtx[0][2] * *yawSin;
    gBillboardMtx[0][1] = camera->mtx[0][1];
    gBillboardMtx[0][2] = camera->mtx[0][0] * *yawSin + camera->mtx[0][2] * *yawCos;
    gBillboardMtx[1][0] = camera->mtx[1][0] * *yawCos - camera->mtx[1][2] * *yawSin;
    gBillboardMtx[1][1] = camera->mtx[1][1];
    gBillboardMtx[1][2] = camera->mtx[1][0] * *yawSin + camera->mtx[1][2] * *yawCos;
    gBillboardMtx[2][0] = camera->mtx[2][0] * *yawCos - camera->mtx[2][2] * *yawSin;
    gBillboardMtx[2][1] = camera->mtx[2][1];
    gBillboardMtx[2][2] = camera->mtx[2][0] * *yawSin + camera->mtx[2][2] * *yawCos;
}

/* Snapshot the right operand before writing the three-column product. */
void MtxMulRot33(float left[][4], float right[][4], float output[][4]) {
    float saved[3][3];
    int row, column;
    for (row = 0; row < 3; row++)
        for (column = 0; column < 3; column++)
            saved[row][column] = right[row][column];
    for (row = 0; row < 3; row++) {
        float x = left[row][0], y = left[row][1], z = left[row][2];
        for (column = 0; column < 3; column++)
            output[row][column] = (x * saved[0][column] + y * saved[1][column]) +
                                  z * saved[2][column];
    }
}

/* Snapshot all four columns of the right operand before writing the product. */
void MtxMulRot34(float left[][4], float right[][4], float output[][4]) {
    float saved[3][4];
    int row, column;
    for (row = 0; row < 3; row++)
        for (column = 0; column < 4; column++)
            saved[row][column] = right[row][column];
    for (row = 0; row < 3; row++) {
        float x = left[row][0], y = left[row][1], z = left[row][2];
        for (column = 0; column < 4; column++)
            output[row][column] = (x * saved[0][column] + y * saved[1][column]) +
                                  z * saved[2][column];
    }
}

/* Wheel transform, full detail: ObjXformWheel mode 0 (24 vertices). Callers pass
   the body and the model-view matrix as the last two arguments; both go unread
   (ObjXformWheel declares the wheel as floats and those two as ints). */
void ObjXformWheelFull(float height, BodyWheel *wheel, float matrix[][4], RacerBody *body, float viewMtx[][4]) {
    ObjXformWheel(height, (float *)wheel, matrix, (int)body, (int)viewMtx, 0);
}

/* Wheel transform, low detail: ObjXformWheel mode 1 (the wheel's alternate y,
   4 vertices). body and viewMtx go unread (ObjXformWheel declares the wheel
   as floats and those two as ints). */
void ObjXformWheelQuad(float height, BodyWheel *wheel, float matrix[][4], RacerBody *body, float viewMtx[][4]) {
    ObjXformWheel(height, (float *)wheel, matrix, (int)body, (int)viewMtx, 1);
}

/* Put a wheel part at its body-frame position (x, y from the wheel record, z =
   height) in matrix, multiply into gModelViewMtx as gPartMtx and project 24
   (mode 0) or 4 (mode 1) vertices through the gXformCursor dst/src pair. */
void ObjXformWheel(float height, float *incomingPosition, float incomingMatrix[][4],
                   int unusedBody, int unusedViewMtx, int mode) {
    float *source;
    OffroadProjectedRecord *record;
    float x, y, z, first, second;
    int last;
    float (*matrix)[4];

    record = (OffroadProjectedRecord *)incomingPosition;
    first = record->f[0];
    matrix = incomingMatrix;
    if (!mode) second = record->f[1];
    else second = record->f[4];
    x = -first;
    matrix[0][3] = first;
    matrix[1][3] = second;
    matrix[2][3] = height;
    if (!mode) {
        second = record->f[4];
        y = -second;
    } else {
        y = -second;
    }
    z = -height;
    matrix[0][3] = matrix[0][0] * x + matrix[0][1] * y + matrix[0][2] * z + matrix[0][3];
    matrix[1][3] = matrix[1][0] * x + matrix[1][1] * y + matrix[1][2] * z + matrix[1][3];
    matrix[2][3] = matrix[2][0] * x + matrix[2][1] * y + matrix[2][2] * z + matrix[2][3];
    MtxMulRot34(gModelViewMtx, matrix, gPartMtx);
    gPartMtx[0][3] += gModelViewMtx[0][3];
    gPartMtx[1][3] += gModelViewMtx[1][3];
    gPartMtx[2][3] += gModelViewMtx[2][3];
    last = mode ? 3 : 23;
    record = gXformCursor;
    source = gXformSrcCursor;
    VecTransformProject(gPartMtx, &source, last, &record);
    gXformSrcCursor = source;
    gXformCursor = record;
}

/* Full 0x1FC-byte retail span. The stream starts with an inclusive last index;
 * retail enters the loop once even for header -1. Output records are selected
 * by vertex index; their first two words hold the X/Y sums (and one product)
 * as floats before being rewritten as halved integers.
 * The incoming height parameter is reused as the vertex Y (the offset is kept
 * in height), the integer depth reuses index, and Z is read through a variable
 * index: retail keeps the 8-byte offset in a register (li 8 hoisted before
 * the loop, addu at the load), which a constant subscript would fold.
 * ObjDrawAll passes the body as a fourth argument (a3); it goes unread. */

void ObjXformVertsOffsetY(float y, float vertices[][3], s32 **streamCursor, RacerBody *body) {
    s32 *stream = *streamCursor;
    float height = y;
    s32 last = *stream++;
    float *mtx;
    float *vert;
    float *out;
    float x, z, a, b, c, d, scale, px, py;
    s32 index;
    s32 k = 2;

    do {
        index = *stream;
        mtx = gModelViewMtxPtr;
        vert = vertices[index];
        x = vert[0];
        z = vert[k];
        y = vert[1] + height;
        out = (float *)gXformVertsPtr;
        out += index * 6;
        a = *mtx++ * x;
        b = *mtx++ * y;
        c = *mtx++ * z;
        a += *mtx++;
        a += b;
        b = *mtx++ * x;
        *out = c;
        c = *mtx++ * y;
        a += *out;
        d = *mtx * z;
        mtx++;
        *out++ = a;
        d += *mtx++;
        *out = b;
        d += c;
        d += b;
        c = *mtx++ * x;
        a = *mtx++ * y;
        *out = d;
        b = *mtx++ * z;
        a += *mtx++;
        a += b + c;
        stream++;
        if (a < 1.0f) a = 1.0f;
        b = out[-1];
        *(s32 *)(out - 1) = (s32)b >> 1;
        c = out[0];
        *(s32 *)out = (s32)c >> 1;
        scale = gFocalLength / a; px = b * scale;
        last--;
        py = c * scale;
        index = (s32)a;
        *(s32 *)(out + 1) = index >> 1;
        *(s32 *)(out + 2) = (s32)px >> 1;
        *(s32 *)(out + 3) = (s32)py >> 1;
    } while (last >= 0);
    *streamCursor = stream;
}

/* BSP walk + leaf draw. Matched 2026-10-29 (pass 47; parked draft history in
   src/nonmatching/parked/ModelDrawBsp.c). Evidence-backed forms, each one
   proven by retail's instructions:
   - `stride` holds 7 in a variable: retail hoists `li t5,7` and multiplies
     with `mult` (GCC 2.7 synthesises any CONST_INT multiplier into shifts,
     and a const local is folded back to 7).
   - Variable reuse, same type: `other` (v1 everywhere) carries the child
     half, the popped index, stride * idx, the node's normal index and the
     draw tail's type / ~type / *5 group offset; `node` (a3) also holds the
     flag table base; `v` (a2) also holds the wheel-slot address; `y` (f4)
     also holds the axle z (frontZ/rearZ); `cnt` (a1) holds -16 and the group count.
   - `n` (a0) also carries the group table argument (retail loads it into a0
     in each arm and copies it to a3 in the jal delay slot): the normal
     table pointer and the s32 table share one pointer variable, hence the
     casts. The normal index goes through `other` (retail lhu v1, then
     sll v0,v1,2 into a fresh register).
   - `seen` holds the loaded flag and then the 1 stored back (retail v0 for
     both, and the 1 is not hoisted out of the draw loop).
   - GfxDrawFace takes three arguments (see its source). The normals are
     gXformSrcCursor read as s8 (it points past the transformed vertices).
   The draw loop is a do-while (loop notes weight its references, which
   orders node before n in global-alloc). */

/* Walk the BSP tree in `nodes` from the camera position gEyeObjSpace, list
   the leaves back to front in gBspLeafList and draw them. Special leaves
   (type -1..-4, the wheels) draw their wheel once per frame instead. */
void ModelDrawBsp(RacerBody *ctx, s32 *nodes)
{
    s32 *sp;
    DrawBspNode **out;
    s32 *node;
    float *eye;
    float *v;
    s8 *n;
    s32 count;
    s32 depth;
    s32 idx;
    s32 other;
    s32 stride;
    float planeDist;
    float x;
    float y;
    float e;

    s32 cnt;
    s32 seen;

    out = gBspLeafList;
    count = 0;
    idx = 0;
    depth = 0;
    sp = gBspStack;
    eye = gEyeObjSpace;
    node = nodes;
    stride = 7;
    goto visit;
next:
    other = stride * idx;
    node = nodes + other;
visit:
    v = gBspVerts;
    n = (s8 *)gXformSrcCursor;
    v += BSP_CORNER0((DrawBspNode *)node);
    x = *eye++;
    x -= *v++;
    y = *eye;
    y -= *v;
    other = ((DrawBspNode *)node)->face.normal;
    n += other * 4;
    planeDist = y * (n[2] * 0.0078125f);
    cnt = -16;
    e = eye[1] - v[1];
    planeDist += e * (n[1] * 0.0078125f);
    eye--;
    depth++;
    if (!(x * (n[3] * 0.0078125f) + planeDist >= 0.0f)) {
        *sp++ = cnt;
        idx = ((DrawBspNode *)node)->children;
        other = (u32)idx >> 16;
        idx &= 0xFFFF;
    } else {
        *sp++ = idx;
        other = ((DrawBspNode *)node)->children;
        idx = (u32)other >> 16;
        other &= 0xFFFF;
    }
    *sp++ = other;
pop:
    if (idx != 0) {
        goto next;
    }
    sp -= 2;
    if (depth != 0) {
        other = sp[0];
        other *= 7;
        idx = sp[1];
        depth--;
        if (other >= 0) {
            node = nodes + other;
            *out++ = (DrawBspNode *)node;
            count++;
        }
        goto pop;
    }
    count--;
    if (count >= 0) {
        idx = count;
        nodes = (s32 *)gBspLeafList;
        do {
            node = (s32 *)*nodes++;
            other = BSP_LEAF_TYPE((DrawBspNode *)node);
            if ((u32)(other + 4) >= 4) {
                GfxDrawFace((SceneObject *)ctx, &((DrawBspNode *)node)->face, gXformVerts);
            } else {
                other = ~other;
                ctx = gDrawObj;
                node = gWheelDrawn;
                seen = node[other];
                if (seen == 0) {
                    node[other] = seen = 1;
                    if (other < 2) {
                        other *= 5;
                        v = (float *)ctx + other;
                        v += 0x20;
                        cnt = gFrontWheelDrawFlag;
                        y = ctx->frontZ;
                        n = (s8 *)gFrontWheelMtx;
                    } else {
                        other *= 5;
                        v = (float *)ctx + other;
                        v += 0x20;
                        cnt = gRearWheelDrawFlag;
                        y = ctx->rearZ;
                        n = (s8 *)gRearWheelMtx;
                    }
                    ObjDrawWheel(y, cnt, v, (float (*)[4])n, (SceneObject *)ctx);
                }
            }
            idx--;
        } while (idx >= 0);
    }
}

/* The third argument points to the body's BodyWheel on entry. Its home slot is
 * then reused as the projection cursor (passed by address) and finally as the
 * sprite-list pointer. Its x is read as *(float *)cursor (BodyWheel.x at
 * offset 0): the member form compiles to a different schedule. `selected`
 * is a u32 word: the LOD index, then the selected record address, then the
 * sprite list. */
void ObjDrawWheel(float height, s32 unusedResource, void *cursor, float transform[][4], SceneObject *owner) {
    BodyWheel *wheel;
    u32 selected;
    u32 *scan;
    float *source;
    float (*product)[4];
    OffroadProjectedRecord *output;
    s32 last;
    u8 *face;

    scan = (u32 *)((BodyWheel *)cursor)->model;
    selected = gObjLod;
    gDrawModelRadius = ((OffroadWheelModel *)scan)->headerValue;
    scan += OFFROAD_SUBMESH_LOD_OFFSET / 4;
    transform[0][3] = *(float *)cursor;
    selected *= 5;
    selected = (u32)(unsigned long)(scan + selected);
    transform[1][3] = ((BodyWheel *)cursor)->y;
    transform[2][3] = height;
    product = gPartMtx;
    MtxMulRot34(gModelViewMtx, transform, product);
    wheel = cursor;
    scan = (u32 *)(unsigned long)selected;
    output = gSubXformVerts;
    cursor = output;
    selected -= OFFROAD_SUBMESH_LOD_OFFSET;
    last = *scan++;
    gPartMtx[0][3] += gModelViewMtx[0][3];
    gPartMtx[1][3] += gModelViewMtx[1][3];
    gPartMtx[2][3] += gModelViewMtx[2][3];
    source = (float *)(unsigned long)*scan;
    scan += 2;
    VecTransformProject(product, &source, last, (OffroadProjectedRecord **)&cursor);
    last = *scan++;
    face = (u8 *)(unsigned long)*scan;
    /* The batch renderer expects the selected record minus the header size. */
    if (((s32 *)(unsigned long)selected)[OFFROAD_SUBMESH_LOD_OFFSET / 4] < 32) {
        GfxDrawMesh(owner, (void *)(unsigned long)selected, (DrawVertex *)output);
    } else {
        for (; last >= 0; last--) {
            GfxDrawFace(owner, (DrawFace *)face, (s32 *)gSubXformVerts);
            face += 24;
        }
    }
    cursor = &wheel->sprites;
    selected = *(u32 *)cursor;
    *(u32 *)cursor = 0;
    if (selected) ObjDrawSpriteList((void *)(unsigned long)selected);
}

/* Plane-gated model draw. The signed plane distance is accumulated over two
 * statements and then added to the Z term (retail's Z + (X + Y) order).
 * The state byte is set to 0x80 for the duration and restored on both exits;
 * jump2 cross-jumping merges the culled path's restore into the shared tail,
 * and its extra reference is what gives `saved` s2 ahead of `owner`. */
void ObjDrawPlaneCulledPart(SceneObject *owner, OffroadModelSubmesh *model)
{
    Camera *camera = gCamera;
    float *translation = &gCullPartMtx[0][3];
    float side, dx;
    u32 saved;
    float (*product)[4];
    float *source;
    OffroadProjectedRecord *output;
    s32 last;
    u8 *face;

    dx = gCullPartMtx[0][1] * (camera->eye.x - *translation);
    dx += gCullPartMtx[1][1] * (camera->eye.y - gCullPartMtx[1][3]);
    side = gCullPartMtx[2][1] * (camera->eye.z - gCullPartMtx[2][3]) + dx;
    saved = gDrawAlpha;
    gDrawAlpha = 0x80;
    if (side < 0.0f) {
        gDrawAlpha = saved;
        return;
    }
    product = gPartMtx;
    MtxMulRot34(camera->mtx, (float (*)[4])(translation - 3), product);
    gPartMtx[0][3] += gCamera->mtx[0][3];
    gPartMtx[1][3] += gCamera->mtx[1][3];
    gPartMtx[2][3] += gCamera->mtx[2][3];
    last = model->lods[0].vertexLast;
    source = (float *)(unsigned long)model->lods[0].vertexSource;
    output = gSubXformVerts;
    VecTransformProject(product, &source, last, &output);
    last = model->lods[0].faceLast;
    face = (u8 *)(unsigned long)model->lods[0].faceDescriptors;
    for (; last >= 0; last--) {
        GfxDrawFace(owner, (DrawFace *)face, (s32 *)gSubXformVerts);
        face += 24;
    }
    gDrawAlpha = saved;
}

/* Draw a list of billboard objects (ObjDrawWheel's pending list): each is
 * placed at its position with the shared billboard rotation, its model's four
 * vertices projected and its first face drawn at the object's alpha; the
 * object's view depth is recorded. The caller supplies a nonempty list.
 * Links are read (and cleared) after face submission. */
void ObjDrawSpriteList(SceneObject *item) {
    u8 savedState = gDrawAlpha;
    Camera *camera;
    SceneModel *model;
    SceneObject *next;
    float *source;
    OffroadProjectedRecord *destination;
loop:
        camera = gCamera;
        gPartMtx[0][3] = camera->mtx[0][0] * item->pos.x + camera->mtx[0][1] * item->pos.y + camera->mtx[0][2] * item->pos.z + camera->mtx[0][3];
        gPartMtx[1][3] = camera->mtx[1][0] * item->pos.x + camera->mtx[1][1] * item->pos.y + camera->mtx[1][2] * item->pos.z + camera->mtx[1][3];
        gPartMtx[2][3] = camera->mtx[2][0] * item->pos.x + camera->mtx[2][1] * item->pos.y + camera->mtx[2][2] * item->pos.z + camera->mtx[2][3];
        item->viewDepth[gViewIndex] = gPartMtx[2][3];
        model = item->model;
        gPartMtx[0][0] = gBillboardMtx[0][0];
        gPartMtx[0][1] = gBillboardMtx[0][1];
        gPartMtx[0][2] = gBillboardMtx[0][2];
        gPartMtx[1][0] = gBillboardMtx[1][0];
        gPartMtx[1][1] = gBillboardMtx[1][1];
        gPartMtx[1][2] = gBillboardMtx[1][2];
        gPartMtx[2][0] = gBillboardMtx[2][0];
        gPartMtx[2][1] = gBillboardMtx[2][1];
        gPartMtx[2][2] = gBillboardMtx[2][2];
        source = model->verts;
        destination = gSubXformVerts;
        VecTransformProject(gPartMtx, &source, 3, &destination);
        gDrawAlpha = item->alpha;
        GfxDrawFace(item, model->faces, (s32 *)gSubXformVerts);
        next = item->next;
        item->next = 0;
        item = next;
        if (item) goto loop; /* not do-while: a loop construct compiles 11 words shorter (loop.c) */
    gDrawAlpha = savedState;
}

/* Fill one vertex: position, texture coordinates and alpha. The values are
 * evaluated before the vertex pointer is read. */
#define SET_VTX(vp, x, y, z, s, t, a)                                       \
    {                                                                       \
        s32 _x = (x), _y = (y), _z = (z), _s = (s), _t = (t);               \
        (vp)->v.ob[0] = _x;                                                 \
        (vp)->v.ob[1] = _y;                                                 \
        (vp)->v.ob[2] = _z;                                                 \
        (vp)->v.tc[0] = _s;                                                 \
        (vp)->v.tc[1] = _t;                                                 \
        (vp)->v.cn[3] = (a);                                                \
    }

/* Draw one textured quad (or triangle when its first and last corners match).
 * The owner's words 0x48/0x4C/0x50 are its palette-offset table, palette base
 * and image base (SceneObject paletteTable/paletteBase/imageBase): face byte 1 picks a table
 * entry, doubled onto the palette base; the face row selects a 128-byte
 * CI4 image row. Vertex fields are 3 * index, so * 2 words reach the
 * index's 0x18-byte projected vertex. */
void GfxDrawFace(SceneObject *owner, DrawFace *face, s32 *verts)
{
    DrawVertex *p0;
    DrawVertex *p1;
    DrawVertex *p2;
    DrawVertex *p3;
    s32 n;
    s32 shade;
    s32 extremes;
    s32 i;
    s32 minT;
    s32 minS;
    s32 maxT;
    s32 maxS;
    s16 texT;
    u16 texS;
    u8 *tex;
    u8 *pal;

    shade = gDrawAlpha;
    if (!(face->flags & 0x100)) {
        return;
    }
    n = 4;
    p0 = (DrawVertex *)&verts[(face->vert01 & 0xFFFF) * 2];
    p1 = (DrawVertex *)&verts[(face->vert01 >> 16) * 2];
    p2 = (DrawVertex *)&verts[(face->vert23 & 0xFFFF) * 2];
    p3 = (DrawVertex *)&verts[(face->vert23 >> 16) * 2];
    if (p0 == p3) {
        n = 3;
    }
    if (GfxQuadOffscreen(p0, p1, p2, p3) != 0 || GfxQuadBackfacing(p0, p1, p2, p3) != 0) {
        return;
    }
    SET_VTX(&gVtxHead[0], p0->x, p0->y, p0->z, (face->uv01 & 0xFF) << 5, (face->uv01 >> 3) & 0x1FE0, shade);
    SET_VTX(&gVtxHead[1], p1->x, p1->y, p1->z, ((face->uv01 >> 16) & 0xFF) << 5, ((face->uv01 >> 24) & 0xFF) << 5, shade);
    SET_VTX(&gVtxHead[2], p2->x, p2->y, p2->z, (face->uv23 & 0xFF) << 5, (face->uv23 >> 3) & 0x1FE0, shade);
    if (n == 4) {
        SET_VTX(&gVtxHead[3], p3->x, p3->y, p3->z, ((face->uv23 >> 16) & 0xFF) << 5, ((face->uv23 >> 24) & 0xFF) << 5, shade);
    }
    extremes = FACE_UV_EXTREMES(face) & 0xFF;
    if (extremes == 0) {
        minT = 0x2000;
        minS = 0x2000;
        maxT = 0;
        i = 0;
        maxS = 0;
        for (; i < n; i++) {
            texT = gVtxHead[i].v.tc[1];
            texS = gVtxHead[i].v.tc[0];
            if (texT < minT) {
                minT = texT;
                extremes &= ~0xC0;
                extremes |= i << 6;
            }
            if (maxT < texT) {
                maxT = texT;
                extremes &= ~0xC;
                extremes |= i << 2;
            }
            if ((s16)texS < minS) {
                minS = (s16)texS;
                extremes &= ~0x30;
                extremes |= i << 4;
            }
            if (maxS < (s16)texS) {
                maxS = (s16)texS;
                extremes &= ~3;
                extremes |= i;
            }
        }
        face->flags |= extremes << 24;
    } else {
        maxS = gVtxHead[extremes & 3].v.tc[0];
        extremes >>= 2;
        maxT = gVtxHead[extremes & 3].v.tc[1];
        extremes >>= 2;
        minS = gVtxHead[extremes & 3].v.tc[0];
        extremes >>= 2;
        minT = gVtxHead[extremes & 3].v.tc[1];
    }
    tex = (u8 *)owner->imageBase;
    pal = (u8 *)owner->paletteBase;
    tex += (face->row << 7);
    pal += ((s32 *)owner->paletteTable)[FACE_PALETTE(face)] * 2;
    GfxLoadTileCI4(tex, minT >> 5, minS >> 5, maxT >> 5, maxS >> 5, pal);
    if (shade != 0xFF) {
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, shade);
        gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    }
    if (n == 3) {
        gSPVertex(gDisplayListHead++, gVtxHead, 3, 0);
        gSP1Triangle(gDisplayListHead++, 1, 0, 2, 0);
        gVtxHead += 3;
    } else {
        gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
        gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
        gVtxHead += 4;
    }
    if (shade != 0xFF) {
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, 0xFF);
        gDPSetRenderMode(gDisplayListHead++, G_RM_TEX_EDGE, G_RM_TEX_EDGE2);
    }
}

/* Fill one vertex: position, texture coordinates and alpha. The values are
 * evaluated before the vertex pointer is read. */
#define SET_VTX(vp, x, y, z, s, t, a)                                       \
    {                                                                       \
        s32 _x = (x), _y = (y), _z = (z), _s = (s), _t = (t);               \
        (vp)->v.ob[0] = _x;                                                 \
        (vp)->v.ob[1] = _y;                                                 \
        (vp)->v.ob[2] = _z;                                                 \
        (vp)->v.tc[0] = _s;                                                 \
        (vp)->v.tc[1] = _t;                                                 \
        (vp)->v.cn[3] = (a);                                                \
    }

/* Draw one textured quad (or triangle when its first and last corners match).
 * The owner's words 0x48/0x4C/0x50 are its palette-offset table, palette base
 * and image base (SceneObject paletteTable/paletteBase/imageBase): face byte 1 picks a table
 * entry, doubled onto the palette base; the face row selects a 128-byte
 * CI4 image row. Vertex fields are 3 * index, so * 2 words reach the
 * index's 0x18-byte projected vertex. */
void GfxDrawFaceFixedAlpha(SceneObject *owner, DrawFace *face, s32 *verts)
{
    DrawVertex *p0;
    DrawVertex *p1;
    DrawVertex *p2;
    DrawVertex *p3;
    s32 n;
    s32 shade;
    s32 extremes;
    s32 i;
    s32 minT;
    s32 minS;
    s32 maxT;
    s32 maxS;
    s16 texT;
    u16 texS;
    u8 *tex;
    u8 *pal;

    shade = 0x40;
    if (!(face->flags & 0x100)) {
        return;
    }
    n = 4;
    p0 = (DrawVertex *)&verts[(face->vert01 & 0xFFFF) * 2];
    p1 = (DrawVertex *)&verts[(face->vert01 >> 16) * 2];
    p2 = (DrawVertex *)&verts[(face->vert23 & 0xFFFF) * 2];
    p3 = (DrawVertex *)&verts[(face->vert23 >> 16) * 2];
    if (p0 == p3) {
        n = 3;
    }
    if (GfxQuadOffscreen(p0, p1, p2, p3) != 0 || GfxQuadBackfacing(p0, p1, p2, p3) != 0) {
        return;
    }
    SET_VTX(&gVtxHead[0], p0->x, p0->y, p0->z, (face->uv01 & 0xFF) << 5, (face->uv01 >> 3) & 0x1FE0, shade);
    SET_VTX(&gVtxHead[1], p1->x, p1->y, p1->z, ((face->uv01 >> 16) & 0xFF) << 5, ((face->uv01 >> 24) & 0xFF) << 5, shade);
    SET_VTX(&gVtxHead[2], p2->x, p2->y, p2->z, (face->uv23 & 0xFF) << 5, (face->uv23 >> 3) & 0x1FE0, shade);
    if (n == 4) {
        SET_VTX(&gVtxHead[3], p3->x, p3->y, p3->z, ((face->uv23 >> 16) & 0xFF) << 5, ((face->uv23 >> 24) & 0xFF) << 5, shade);
    }
    extremes = FACE_UV_EXTREMES(face) & 0xFF;
    if (extremes == 0) {
        minT = 0x2000;
        minS = 0x2000;
        maxT = 0;
        i = 0;
        maxS = 0;
        for (; i < n; i++) {
            texT = gVtxHead[i].v.tc[1];
            texS = gVtxHead[i].v.tc[0];
            if (texT < minT) {
                minT = texT;
                extremes &= ~0xC0;
                extremes |= i << 6;
            }
            if (maxT < texT) {
                maxT = texT;
                extremes &= ~0xC;
                extremes |= i << 2;
            }
            if ((s16)texS < minS) {
                minS = (s16)texS;
                extremes &= ~0x30;
                extremes |= i << 4;
            }
            if (maxS < (s16)texS) {
                maxS = (s16)texS;
                extremes &= ~3;
                extremes |= i;
            }
        }
        face->flags |= extremes << 24;
    } else {
        maxS = gVtxHead[extremes & 3].v.tc[0];
        extremes >>= 2;
        maxT = gVtxHead[extremes & 3].v.tc[1];
        extremes >>= 2;
        minS = gVtxHead[extremes & 3].v.tc[0];
        extremes >>= 2;
        minT = gVtxHead[extremes & 3].v.tc[1];
    }
    tex = (u8 *)owner->imageBase;
    pal = (u8 *)owner->paletteBase;
    tex += (face->row << 7);
    pal += ((s32 *)owner->paletteTable)[FACE_PALETTE(face)] * 2;
    GfxLoadTileCI4(tex, minT >> 5, minS >> 5, maxT >> 5, maxS >> 5, pal);
    gDPSetCombine(gDisplayListHead++, 0x119823, 0xFF33FFFF);
    gDPSetRenderMode(gDisplayListHead++, 0x504240, 0);
    if (n == 3) {
        gSPVertex(gDisplayListHead++, gVtxHead, 3, 0);
        gSP1Triangle(gDisplayListHead++, 1, 0, 2, 0);
        gVtxHead += 3;
    } else {
        gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
        gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
        gVtxHead += 4;
    }
    gDPSetCombine(gDisplayListHead++, 0x119623, 0xFF2FFFFF);
    gDPSetRenderMode(gDisplayListHead++, 0xF0A7008, 0);
}

/* Draw a whole mesh: upload its vertices in batches of 32, then set each
 * visible face's texture coordinates and draw it. ObjDrawWheel calls it only
 * when the LOD's last vertex index is below 32 (one cache load, faces patch
 * their ST with gSPModifyVertex) and passes the LOD record minus 0x1C, so the
 * SceneModel's lastVert..faces are that LOD. Face fields as in GfxDrawFace;
 * retail divides the vertex offsets as signed words, hence the (s32) casts. */
void GfxDrawMesh(SceneObject *owner, SceneModel *mesh, DrawVertex *pts)
{
    s32 alpha;
    s32 i;
    s32 i0;
    s32 i1;
    s32 i2;
    s32 i3;
    s16 texS[4];
    s16 texT[4];
    s32 base;
    s32 cnt;
    s32 n;
    s32 j;
    DrawFace *face;
    DrawVertex *p0;
    DrawVertex *p1;
    DrawVertex *p2;
    DrawVertex *p3;
    s32 extremes;
    s32 x;
    s32 y;
    s32 z;
    s32 minT;
    s32 minS;
    s32 maxT;
    s32 maxS;
    u8 *tex;
    u8 *pal;

    base = 0;
    n = mesh->lastVert + 1;
    alpha = gDrawAlpha;
    while (n != 0) {
        cnt = 32;
        if (n < 33) {
            cnt = n;
        }
        for (j = 0; j < cnt; j++) {
            x = pts[j + base].x;
            y = pts[j + base].y;
            z = pts[j + base].z;
            gVtxHead[j].v.tc[0] = 0;
            gVtxHead[j].v.tc[1] = 0;
            gVtxHead[j].v.ob[0] = x;
            gVtxHead[j].v.ob[1] = y;
            gVtxHead[j].v.ob[2] = z;
            gVtxHead[j].v.cn[3] = alpha;
        }
        n -= cnt;
        gSPVertex(gDisplayListHead++, gVtxHead, cnt, base);
        gVtxHead += cnt;
        base += cnt;
    }
    if (alpha != 0xFF) {
        gDPPipeSync(gDisplayListHead++);
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, alpha);
        gDPSetRenderMode(gDisplayListHead++, 0x504240, 0);
    }
    i = 0;
    face = mesh->faces;
    for (; i <= mesh->lastFace; i++, face++) {
        n = 4;
        if (!(face->flags & 0x100)) {
            continue;
        }
        i0 = ((s32)face->vert01 & 0xFFFF) / 3;
        i1 = (((s32)face->vert01 >> 16) & 0xFFFF) / 3;
        i2 = ((s32)face->vert23 & 0xFFFF) / 3;
        i3 = (((s32)face->vert23 >> 16) & 0xFFFF) / 3;
        p0 = &pts[i0];
        p1 = &pts[i1];
        p2 = &pts[i2];
        p3 = &pts[i3];
        if (p0 == p3) {
            n = 3;
        }
        if (GfxQuadOffscreen(p0, p1, p2, p3) != 0 || GfxQuadBackfacing(p0, p1, p2, p3) != 0) {
            continue;
        }
        texS[0] = (face->uv01 & 0xFF) << 5;
        texT[0] = ((face->uv01 >> 8) & 0xFF) << 5;
        gSPModifyVertex(gDisplayListHead++, i0, G_MWO_POINT_ST, (texS[0] << 16) | texT[0]);
        texS[1] = ((face->uv01 >> 16) & 0xFF) << 5;
        texT[1] = ((face->uv01 >> 24) & 0xFF) << 5;
        gSPModifyVertex(gDisplayListHead++, i1, G_MWO_POINT_ST, (texS[1] << 16) | texT[1]);
        texS[2] = (face->uv23 & 0xFF) << 5;
        texT[2] = ((face->uv23 >> 8) & 0xFF) << 5;
        gSPModifyVertex(gDisplayListHead++, i2, G_MWO_POINT_ST, (texS[2] << 16) | texT[2]);
        if (n == 4) {
            texS[3] = ((face->uv23 >> 16) & 0xFF) << 5;
            texT[3] = ((face->uv23 >> 24) & 0xFF) << 5;
            gSPModifyVertex(gDisplayListHead++, i3, G_MWO_POINT_ST, (texS[3] << 16) | texT[3]);
        }
        extremes = (face->flags >> 24) & 0xFF;
        if (extremes == 0) {
            minT = 0x2000;
            minS = 0x2000;
            maxT = 0;
            j = 0;
            maxS = 0;
            for (; j < n; j++) {
                if (texT[j] < minT) {
                    minT = texT[j];
                    extremes &= ~0xC0;
                    extremes |= j << 6;
                }
                if (maxT < texT[j]) {
                    maxT = texT[j];
                    extremes &= ~0xC;
                    extremes |= j << 2;
                }
                if (texS[j] < minS) {
                    minS = texS[j];
                    extremes &= ~0x30;
                    extremes |= j << 4;
                }
                if (maxS < texS[j]) {
                    maxS = texS[j];
                    extremes &= ~3;
                    extremes |= j;
                }
            }
            face->flags |= extremes << 24;
        } else {
            maxS = texS[extremes & 3];
            extremes >>= 2;
            maxT = texT[extremes & 3];
            extremes >>= 2;
            minS = texS[extremes & 3];
            extremes >>= 2;
            minT = texT[extremes & 3];
        }
        tex = (u8 *)owner->imageBase;
        pal = (u8 *)owner->paletteBase;
        tex += (FACE_NORMAL_ROW(face) & 0xFFFF) << 7;
        pal += ((s32 *)owner->paletteTable)[(face->flags >> 16) & 0xFF] * 2;
        GfxLoadTileCI4(tex, minT >> 5, minS >> 5, maxT >> 5, maxS >> 5, pal);
        if (n == 3) {
            gSP1Triangle(gDisplayListHead++, i1, i0, i2, 0);
        } else {
            gSP2Triangles(gDisplayListHead++, i1, i0, i3, 0, i1, i3, i2, 0);
        }
    }
    if (alpha != 0xFF) {
        gDPPipeSync(gDisplayListHead++);
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, 0xFF);
        gDPSetRenderMode(gDisplayListHead++, 0xF0A7008, 0);
    }
}

/* 1 when all four projected vertices (sx, sy) lie beyond the same
   screen edge (x past +-128 or y past +-100), else 0. */
int GfxQuadOffscreen(DrawVertex *a, DrawVertex *b, DrawVertex *c, DrawVertex *d) {
    int maxX = d->sx, x = a->sx, minX = maxX;
    int maxY, minY, y, yB, yC;
    if (x < minX) minX = x;
    if (maxX < x) maxX = x;
    x = b->sx;
    if (x < minX) minX = x;
    if (maxX < x) maxX = x;
    x = c->sx;
    if (x < minX) minX = x;
    if (maxX < x) maxX = x;
    maxY = d->sy;
    y = a->sy;
    minY = maxY;
    if (maxY < y) maxY = y;
    if (y < minY) minY = y;
    yB = b->sy;
    if (maxY < yB) maxY = yB;
    if (yB < minY) minY = yB;
    yC = c->sy;
    if (maxY < yC) maxY = yC;
    if (yC < minY) minY = yC;
    if ((minX > 128) | (maxX < -128) || (minY > 100) | (maxY < -100)) return 1;
    return 0;
}

/* Back-face test on four projected vertices (sx, sy): 0 when any
   vertex has a negative depth z, else 1 when both corner cross products (at b and at
   d) show the quad wound away from the viewer. Unsigned arithmetic keeps retail's
   wraparound. */
int GfxQuadBackfacing(DrawVertex *a, DrawVertex *b, DrawVertex *c, DrawVertex *d) {
    unsigned int ax, bx, by, cx, cy, ay, dx, dy;
    unsigned int first, second, delta;

    first = a->z | b->z | c->z | d->z;
    if ((int)first < 0) {
        return 0;
    }
    ax = a->sx;
    bx = b->sx;
    cy = c->sy;
    by = b->sy;
    first = ax - bx;
    delta = cy - by;
    first *= delta;
    cx = c->sx;
    ay = a->sy;
    delta = cx - bx;
    second = ay - by;
    second *= delta;
    if ((int)(first - second) < 0) {
        dx = d->sx;
        dy = d->sy;
        first = ax - dx;
        delta = cy - dy;
        first *= delta;
        delta = cx - dx;
        second = ay - dy;
        second *= delta;
        return (int)(first - second) >= 0;
    }
    return 0;
}

/* Draw a screen-space textured quad as a strip of quads, each small enough for
 * one texture load (at most 0x708 texels per strip). */
void GfxDrawSprite(DrawBlit *spr)
{
    s32 texS[4];
    s32 texT[4];
    s32 i;
    s32 k;
    s32 minX;
    s32 maxX;
    s32 minY;
    s32 maxY;
    s32 width;
    s32 height;
    s32 rows;
    s32 n;
    s32 dt;
    s32 dya;
    s32 dyb;
    s32 dxa;
    s32 dxb;
    s16 xa;
    s16 xb;
    s16 ya;
    s16 yb;
    s16 ta;
    s16 nxa;
    s16 nxb;
    s16 nya;
    s16 nyb;
    s16 tb;
    s16 s0;
    s16 s1;
    u8 *texture;
    u8 *palette;

    if (gScreenBlanked != 0) {
        return;
    }
    if (!(spr->flags & 0x100)) {
        GfxDrawFlatQuad();
        return;
    }
    if (spr->flags & 0x4000) {
        GfxDrawSpriteCI8(spr);
        return;
    }
    texture = (u8 *)spr->texture;
    palette = (u8 *)spr->palette;
    if ((u32)(texture - 0x80000000) > 0x400000 || (u32)(palette - 0x80000000) > 0x400000) {
        return;
    }
    if ((s32)texture & 7 || (s32)palette & 7) {
        return;
    }
    minX = maxX = spr->x0;
    if (spr->x1 < minX) minX = spr->x1;
    if (maxX < spr->x1) maxX = spr->x1;
    if (spr->x2 < minX) minX = spr->x2;
    if (maxX < spr->x2) maxX = spr->x2;
    if (spr->x3 < minX) minX = spr->x3;
    if (maxX < spr->x3) maxX = spr->x3;
    minY = maxY = spr->y0;
    if (spr->y1 < minY) minY = spr->y1;
    if (maxY < spr->y1) maxY = spr->y1;
    if (spr->y2 < minY) minY = spr->y2;
    if (maxY < spr->y2) maxY = spr->y2;
    if (spr->y3 < minY) minY = spr->y3;
    if (maxY < spr->y3) maxY = spr->y3;
    if (minX > 0x200 || maxX < 0) {
        return;
    }
    if (minY > 0x190 || maxY < 0) {
        return;
    }
    if (spr->flags & 0x200) {
        for (i = 0; i < 4; i++) {
            texS[i] = BLIT_S(spr, i);
            texT[i] = BLIT_T(spr, i);
        }
    } else {
        for (i = 0; i < 4; i++) {
            texS[i] = BLIT_S(spr, i) * 0.625f;
            texT[i] = BLIT_T(spr, i) * 0.6f;
        }
    }
    width = (texS[1] - texS[0] < 0 ? texS[0] - texS[1] : texS[1] - texS[0]) + 1;
    height = (texT[2] - texT[1] < 0 ? texT[1] - texT[2] : texT[2] - texT[1]) + 1;
    width += width & 1;
    width >>= 1;
    rows = 0x708 / ((width + 7) & ~7);
    n = height / rows;
    if (height % rows != 0) {
        n++;
    }
    dya = ((spr->y3 - spr->y0) << 5) / n;
    dyb = ((spr->y2 - spr->y1) << 5) / n;
    dxa = ((spr->x3 - spr->x0) << 5) / n;
    dxb = ((spr->x2 - spr->x1) << 5) / n;
    if ((dya == 0 || dyb == 0) && n >= 2) {
        return;
    }
    xa = (spr->x0 - 0x100) << 5;
    xb = (spr->x1 - 0x100) << 5;
    ya = (0xC8 - spr->y0) << 5;
    dt = (height << 5) / n;
    yb = (0xC8 - spr->y1) << 5;
    s0 = texS[0] << 5;
    s1 = texS[1] << 5;
    ta = texT[0] << 5;
    if (!(spr->flags & 0x1000)) {
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF);
    }
    for (k = 0; k < n - 1; k++) {
        nxb = xb + dxb;
        nxa = xa + dxa;
        nyb = yb - dyb;
        nya = ya - dya;
        tb = ta + dt;
        if (s0 < s1) {
            minX = s0 >> 5;
            maxX = s1 >> 5;
        } else {
            minX = s1 >> 5;
            maxX = s0 >> 5;
        }
        if (ta < tb) {
            minY = ta >> 5;
            maxY = tb >> 5;
        } else {
            minY = tb >> 5;
            maxY = ta >> 5;
        }
        SetVtx(&gVtxHead[0], xa >> 5, ya >> 5, gFocalLength, s0, ta);
        SetVtx(&gVtxHead[1], xb >> 5, yb >> 5, gFocalLength, s1, ta);
        SetVtx(&gVtxHead[2], nxb >> 5, nyb >> 5, gFocalLength, s1, tb);
        SetVtx(&gVtxHead[3], nxa >> 5, nya >> 5, gFocalLength, s0, tb);
        GfxLoadTileCI4(texture, minY, minX, maxY, maxX, palette);
        gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
        gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
        gVtxHead += 4;
        xa = nxa;
        xb = nxb;
        ya = nya;
        yb = nyb;
        ta = tb;
    }
    nxb = (spr->x2 - 0x100) << 5;
    nxa = (spr->x3 - 0x100) << 5;
    nyb = (0xC8 - spr->y2) << 5;
    nya = (0xC8 - spr->y3) << 5;
    tb = texT[3] << 5;
    if (s0 < s1) {
        minX = s0 >> 5;
        maxX = s1 >> 5;
    } else {
        minX = s1 >> 5;
        maxX = s0 >> 5;
    }
    if (ta < tb) {
        minY = ta >> 5;
        maxY = tb >> 5;
    } else {
        minY = tb >> 5;
        maxY = ta >> 5;
    }
    SetVtx(&gVtxHead[0], xa >> 5, ya >> 5, gFocalLength, s0, ta);
    SetVtx(&gVtxHead[1], xb >> 5, yb >> 5, gFocalLength, s1, ta);
    SetVtx(&gVtxHead[2], nxb >> 5, nyb >> 5, gFocalLength, s1, tb);
    SetVtx(&gVtxHead[3], nxa >> 5, nya >> 5, gFocalLength, s0, tb);
    GfxLoadTileCI4(texture, minY, minX, maxY, maxX, palette);
    gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
    gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
    gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, 0xFF);
    gVtxHead += 4;
}

/* GfxDrawSprite's flag-0x4000 path: the same strip renderer, with the strip
 * width taken from the full texture width and GfxLoadTileCI8 loading each
 * strip's texture. */
void GfxDrawSpriteCI8(DrawBlit *spr)
{
    s32 texS[4];
    s32 texT[4];
    s32 i;
    s32 k;
    s32 minX;
    s32 maxX;
    s32 minY;
    s32 maxY;
    s32 width;
    s32 height;
    s32 rows;
    s32 n;
    s32 dt;
    s32 dya;
    s32 dyb;
    s32 dxa;
    s32 dxb;
    s16 xa;
    s16 xb;
    s16 ya;
    s16 yb;
    s16 ta;
    s16 nxa;
    s16 nxb;
    s16 nya;
    s16 nyb;
    s16 tb;
    s16 s0;
    s16 s1;
    u8 *texture;
    u8 *palette;

    texture = (u8 *)spr->texture;
    palette = (u8 *)spr->palette;
    if ((u32)(texture - 0x80000000) > 0x400000 || (u32)(palette - 0x80000000) > 0x400000) {
        return;
    }
    if ((s32)texture & 7 || (s32)palette & 7) {
        return;
    }
    minX = maxX = spr->x0;
    if (spr->x1 < minX) minX = spr->x1;
    if (maxX < spr->x1) maxX = spr->x1;
    if (spr->x2 < minX) minX = spr->x2;
    if (maxX < spr->x2) maxX = spr->x2;
    if (spr->x3 < minX) minX = spr->x3;
    if (maxX < spr->x3) maxX = spr->x3;
    minY = maxY = spr->y0;
    if (spr->y1 < minY) minY = spr->y1;
    if (maxY < spr->y1) maxY = spr->y1;
    if (spr->y2 < minY) minY = spr->y2;
    if (maxY < spr->y2) maxY = spr->y2;
    if (spr->y3 < minY) minY = spr->y3;
    if (maxY < spr->y3) maxY = spr->y3;
    if (minX > 0x200 || maxX < 0) {
        return;
    }
    if (minY > 0x190 || maxY < 0) {
        return;
    }
    if (spr->flags & 0x200) {
        for (i = 0; i < 4; i++) {
            texS[i] = BLIT_S(spr, i);
            texT[i] = BLIT_T(spr, i);
        }
    } else {
        for (i = 0; i < 4; i++) {
            texS[i] = BLIT_S(spr, i) * 0.625f;
            texT[i] = BLIT_T(spr, i) * 0.6f;
        }
    }
    width = (texS[1] - texS[0] < 0 ? texS[0] - texS[1] : texS[1] - texS[0]) + 1;
    height = (texT[2] - texT[1] < 0 ? texT[1] - texT[2] : texT[2] - texT[1]) + 1;
    rows = 0x708 / ((width + 7) & ~7);
    n = height / rows;
    if (height % rows != 0) {
        n++;
    }
    dya = ((spr->y3 - spr->y0) << 5) / n;
    dyb = ((spr->y2 - spr->y1) << 5) / n;
    dxa = ((spr->x3 - spr->x0) << 5) / n;
    dxb = ((spr->x2 - spr->x1) << 5) / n;
    if (dya == 0 || dyb == 0) {
        return;
    }
    xa = (spr->x0 - 0x100) << 5;
    xb = (spr->x1 - 0x100) << 5;
    ya = (0xC8 - spr->y0) << 5;
    dt = (height << 5) / n;
    yb = (0xC8 - spr->y1) << 5;
    s0 = texS[0] << 5;
    s1 = texS[1] << 5;
    ta = texT[0] << 5;
    if (!(spr->flags & 0x1000)) {
        gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF);
    }
    for (k = 0; k < n - 1; k++) {
        nxb = xb + dxb;
        nxa = xa + dxa;
        nyb = yb - dyb;
        nya = ya - dya;
        tb = ta + dt;
        if (s0 < s1) {
            minX = s0 >> 5;
            maxX = s1 >> 5;
        } else {
            minX = s1 >> 5;
            maxX = s0 >> 5;
        }
        if (ta < tb) {
            minY = ta >> 5;
            maxY = tb >> 5;
        } else {
            minY = tb >> 5;
            maxY = ta >> 5;
        }
        SetVtx(&gVtxHead[0], xa >> 5, ya >> 5, gFocalLength, s0, ta);
        SetVtx(&gVtxHead[1], xb >> 5, yb >> 5, gFocalLength, s1, ta);
        SetVtx(&gVtxHead[2], nxb >> 5, nyb >> 5, gFocalLength, s1, tb);
        SetVtx(&gVtxHead[3], nxa >> 5, nya >> 5, gFocalLength, s0, tb);
        GfxLoadTileCI8(texture, minY, minX, maxY, maxX, palette);
        gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
        gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
        gVtxHead += 4;
        xa = nxa;
        xb = nxb;
        ya = nya;
        yb = nyb;
        ta = tb;
    }
    nxb = (spr->x2 - 0x100) << 5;
    nxa = (spr->x3 - 0x100) << 5;
    nyb = (0xC8 - spr->y2) << 5;
    nya = (0xC8 - spr->y3) << 5;
    tb = texT[3] << 5;
    if (s0 < s1) {
        minX = s0 >> 5;
        maxX = s1 >> 5;
    } else {
        minX = s1 >> 5;
        maxX = s0 >> 5;
    }
    if (ta < tb) {
        minY = ta >> 5;
        maxY = tb >> 5;
    } else {
        minY = tb >> 5;
        maxY = ta >> 5;
    }
    SetVtx(&gVtxHead[0], xa >> 5, ya >> 5, gFocalLength, s0, ta);
    SetVtx(&gVtxHead[1], xb >> 5, yb >> 5, gFocalLength, s1, ta);
    SetVtx(&gVtxHead[2], nxb >> 5, nyb >> 5, gFocalLength, s1, tb);
    SetVtx(&gVtxHead[3], nxa >> 5, nya >> 5, gFocalLength, s0, tb);
    GfxLoadTileCI8(texture, minY, minX, maxY, maxX, palette);
    gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
    gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
    gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, 0xFF);
    gVtxHead += 4;
}

/* Flat-coloured screen quad (1,104 bytes incl. one padding word). Matching notes:
 * - The corners were once a const field; the plain shared DrawBlit compiles
 *   to the same code (x3 is kept from the min/max code).
 * - Each alpha byte store (QImode, varying address) makes CSE drop memory,
 *   so the vertex pointer and the depth are reloaded per vertex.
 * - The depth is converted through an int (`(s32)z`): an SI fix result is a
 *   birthing insn, so each trunc sits next to its store.
 * - x0..x2 are loaded together and offset in place (set twice, so not
 *   pulled down to their stores).
 * - Vertices 1..3 read the depth into their own float (z1..z3) before the
 *   vertex's first store: the load is then emitted before the pointer
 *   reload, and sched's luid tie-break keeps retail's depth-first order.
 * - The colour channels r, g, b are computed right after the colour load
 *   (retail's v0/v1 packing order). */

/* Draw a flat-coloured screen quad, skipped when fully off screen. */
void GfxDrawFlatQuad(DrawBlit *quad)
{
    u16 *color;
    s32 minx, maxx, miny, maxy;
    s32 x0, x1, x2, x3, y0, y1, y2, y3;
    u32 rgba5551, r, g, b;
    s32 alpha;
    float z1, z2, z3;

    if (gScreenBlanked != 0) {
        return;
    }
    color = (u16 *)quad->palette + BLIT_COLOR_INDEX(quad);
    if ((u32)color - 0x80000000 > 0x400000) {
        color = &gDefaultQuadColor;
    }
    minx = maxx = quad->x0;
    if (quad->x1 < minx) minx = quad->x1;
    if (maxx < quad->x1) maxx = quad->x1;
    if (quad->x2 < minx) minx = quad->x2;
    if (maxx < quad->x2) maxx = quad->x2;
    x3 = quad->x3;
    if (x3 < minx) minx = x3;
    if (maxx < x3) maxx = x3;
    y0 = quad->y0;
    miny = maxy = y0;
    y1 = quad->y1;
    if (y1 < miny) miny = y1;
    if (maxy < y1) maxy = y1;
    y2 = quad->y2;
    if (y2 < miny) miny = y2;
    if (maxy < y2) maxy = y2;
    y3 = quad->y3;
    if (y3 < miny) miny = y3;
    if (maxy < y3) maxy = y3;
    if (minx > 512 || maxx < 0) {
        return;
    }
    if (miny > 400 || maxy < 0) {
        return;
    }
    x0 = quad->x0;
    x1 = quad->x1;
    x2 = quad->x2;
    x0 -= 256;
    x1 -= 256;
    x2 -= 256;
    alpha = (quad->flags & 0x2000) ? 0x80 : 0xFF;
    rgba5551 = *color;
    r = (rgba5551 >> 11) << 3;
    g = ((rgba5551 >> 6) & 0x1F) << 3;
    b = ((rgba5551 >> 1) & 0x1F) << 3;
    gVtxHead[0].v.ob[0] = x0;
    gVtxHead[0].v.ob[1] = 200 - y0;
    gVtxHead[0].v.ob[2] = (s32)gFocalLength;
    gVtxHead[0].v.tc[0] = 0;
    gVtxHead[0].v.tc[1] = 0;
    gVtxHead[0].v.cn[3] = alpha;
    z1 = gFocalLength;
    gVtxHead[1].v.ob[0] = x1;
    gVtxHead[1].v.ob[1] = 200 - y1;
    gVtxHead[1].v.ob[2] = (s32)z1;
    gVtxHead[1].v.tc[0] = 0;
    gVtxHead[1].v.tc[1] = 0;
    gVtxHead[1].v.cn[3] = alpha;
    z2 = gFocalLength;
    gVtxHead[2].v.ob[0] = x2;
    gVtxHead[2].v.ob[1] = 200 - y2;
    gVtxHead[2].v.ob[2] = (s32)z2;
    gVtxHead[2].v.tc[0] = 0;
    gVtxHead[2].v.tc[1] = 0;
    gVtxHead[2].v.cn[3] = alpha;
    z3 = gFocalLength;
    gVtxHead[3].v.ob[0] = x3 - 256;
    gVtxHead[3].v.ob[1] = 200 - y3;
    gVtxHead[3].v.ob[2] = (s32)z3;
    gVtxHead[3].v.tc[0] = 0;
    gVtxHead[3].v.tc[1] = 0;
    gVtxHead[3].v.cn[3] = alpha;
    gDPPipeSync(gDisplayListHead++);
    gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, r, g, b, alpha);
    gDPSetCombineMode(gDisplayListHead++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    if (quad->flags & 0x2000) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    }
    gSPTexture(gDisplayListHead++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF);
    gSPVertex(gDisplayListHead++, gVtxHead, 4, 0);
    gSP2Triangles(gDisplayListHead++, 1, 0, 3, 0, 1, 3, 2, 0);
    gDPPipeSync(gDisplayListHead++);
    gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATERGBA_PRIM, G_CC_MODULATERGBA_PRIM);
    gDPSetPrimColor(gDisplayListHead++, 0xFF, 0xFF, gPrimColorR, gPrimColorG, gPrimColorB, 0xFF);
    if (quad->flags & 0x2000) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_TEX_EDGE, G_RM_TEX_EDGE2);
    }
    gSPTexture(gDisplayListHead++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    gVtxHead += 4;
}

/* Start a frame: wait for a free graphics buffer, reset the cached
   texture/palette ids, select the frame's work area, clear segments 1, 2
   and 0, run the setup display lists for the mode (1: race view, with the
   two variants picked by gViewIndex bit 0 and an extra list unless
   gScreenBlanked; otherwise the menu view), set texture filter and dither from
   the option tables, load an inverted-z frustum as the projection, identity
   as the modelview, and set the primitive colour. */
void GfxBeginFrame(s32 mode)
{
    while (GfxBeginList() != 0) {
    }
    gGfxFrameUnusedA = -1;
    gGfxFrameUnusedB = -1;
    gVtxHead = (Vtx *)gVtxBuffers[gGfxBufferIndex];
    gSPSegment(gDisplayListHead++, 1, 0);
    gSPSegment(gDisplayListHead++, 2, 0);
    gSPSegment(gDisplayListHead++, 0, 0);
    if (mode == 1) {
        if (!(gViewIndex & 1)) {
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitBottomHalf));
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlClearFrame2));
            if (gScreenBlanked == 0) {
                gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlCopyTopHalf));
            }
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitBottomHalf));
            gDPSetTextureFilter(gDisplayListHead++, gTexFilterModes[gTexFilterSetting]);
            gDPSetColorDither(gDisplayListHead++, gDitherModes[gDitherSetting]);
            guFrustumF(gProjMtxF, -128.0f, 128.0f, -50.0f, 50.0f, gFocalLength / 2.0f, 32767.0f, 0.08f);
        } else {
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitTopHalf));
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlClearFrame));
            if (gScreenBlanked == 0) {
                gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlCopyBottomHalf));
            }
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitTopHalf));
            gDPSetTextureFilter(gDisplayListHead++, gTexFilterModes[gTexFilterSetting]);
            gDPSetColorDither(gDisplayListHead++, gDitherModes[gDitherSetting]);
            guFrustumF(gProjMtxF, -128.0f, 128.0f, -50.0f, 50.0f, gFocalLength / 2.0f, 32767.0f, 0.08f);
        }
    } else {
        gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitFullScreen));
        gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlClearFrame));
        gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitFullScreen));
        gDPSetTextureFilter(gDisplayListHead++, gTexFilterModes[gTexFilterSetting]);
        gDPSetColorDither(gDisplayListHead++, gDitherModes[gDitherSetting]);
        guFrustumF(gProjMtxF, -128.0f, 128.0f, -100.0f, 100.0f, gFocalLength / 2.0f, 32767.0f, 0.08f);
    }
    gProjMtxF[2][0] = -gProjMtxF[2][0];
    gProjMtxF[2][1] = -gProjMtxF[2][1];
    gProjMtxF[2][2] = -gProjMtxF[2][2];
    gProjMtxF[2][3] = -gProjMtxF[2][3];
    guMtxF2L(gProjMtxF, &gProjMtx);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gProjMtx), G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    guMtxIdent(&gIdentityMtx);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gIdentityMtx), G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
    gDPSetPrimColor(gDisplayListHead++, 255, 255, gPrimColorR, gPrimColorG, gPrimColorB, 255);
}

/* Load a CI4 image tile (rows of 256 texels; top/left/bottom/right in texels) and
   its 256-colour palette into TMEM. image and palette are KSEG0 addresses. */
int GfxLoadTileCI4(u8 *image, u32 top, int left, u32 bottom, int right, u8 *palette) {
    gDPLoadTextureTile_4b(gDisplayListHead++, image - 0x80000000u,
        G_IM_FMT_CI, 256, 0, left, top, right, bottom, 0, 0, 0, 0, 0, 0, 0);
    gDPLoadTLUT_pal256(gDisplayListHead++, palette - 0x80000000u);
    return 1;
}

/* Load a CI8 image tile (rows of 256 texels; top/left/bottom/right in texels) and
   its 256-colour palette into TMEM. image and palette are KSEG0 addresses. */
int GfxLoadTileCI8(u8 *image, u32 top, int left, u32 bottom, int right, u8 *palette) {
    gDPLoadTextureTile(gDisplayListHead++, image - 0x80000000u,
        G_IM_FMT_CI, G_IM_SIZ_8b, 256, 0, left, top, right, bottom,
        0, 0, 0, 0, 0, 0, 0);
    gDPLoadTLUT_pal256(gDisplayListHead++, palette - 0x80000000u);
    return 1;
}

/* The count argument is an inclusive last index; the sixth output word is untouched. */
void VecTransformProject(float matrix[][4], float **sourceCursor, int last,
                   OffroadProjectedRecord **destinationCursor) {
    float *source = *sourceCursor;
    OffroadProjectedRecord *destination = *destinationCursor;
    float m00 = matrix[0][0], m01 = matrix[0][1], m02 = matrix[0][2];
    float m10 = matrix[1][0], m11 = matrix[1][1], m12 = matrix[1][2];
    float m20 = matrix[2][0], m21 = matrix[2][1], m22 = matrix[2][2];
    float x, y, z, scale;
    int count = last;

    for (; last >= 0; last--) {
        x = source[0];
        y = source[1];
        z = source[2];

        destination->f[0] = x * m00 + y * m01 + z * m02;
        destination->f[1] = x * m10 + y * m11 + z * m12;
        destination->f[2] = x * m20 + y * m21 + z * m22;
        source += 3;
        destination++;
    }
    *sourceCursor = source;
    destination = *destinationCursor;
    last = count;
    /* x, y and z now hold the translation column. */
    x = matrix[0][3];
    y = matrix[1][3];
    z = matrix[2][3];
    scale = gFocalLength;
    for (; last >= 0; last--) {
        float depth = destination->f[2] + z;
        float screenX = destination->f[0] + x;
        float screenY = destination->f[1] + y;
        int negative = screenX < 0.0f;
        float magnitude = fabs(depth);
        float inverse;
        float projectedX, projectedY;
        int halfDepth;

        /* Near-zero depths take their sign from X, not from depth. */
        if (magnitude < 1.0f) {
            depth = 1.0f;
            if (negative) {
                depth = -1.0f;
            }
        }
        inverse = scale / depth;
        halfDepth = (int)depth >> 1;
        destination->i[0] = (int)screenX >> 1;
        projectedX = screenX * inverse;
        destination->i[1] = (int)screenY >> 1;
        projectedY = screenY * inverse;
        if (halfDepth > 32767) {
            halfDepth = 32767;
        }
        destination->i[2] = halfDepth;
        destination->i[3] = (int)projectedX >> 1;
        destination->i[4] = (int)projectedY >> 1;
        destination++;
    }
    *destinationCursor = destination;
}

/* 800176DC is the continuation of this eight-record loop, not another entry. */
void SkyLoad(int index) {
    u32 selector = gSkyAssetIds[index];
    u32 palette;
    float scale;
    int recordIndex;
    u32 recordFlags;
    u32 oddCorner2;

    if (selector != 0xFFFFFFFFu)
        AssetLoad((int)selector, 0);
    palette = AssetDescUnpack((SheetDesc *)gSkyAssetDescs[index],
                            &gSkyTexture);
    recordIndex = 0;
    recordFlags = 0x100;
    oddCorner2 = 0xAEFF;
    gSkyPalette = palette;
    gPrimColorR = gSkyPrimColors[index].r;
    gPrimColorG = gSkyPrimColors[index].g;
    gPrimColorB = gSkyPrimColors[index].b;
    for (; recordIndex < 8; recordIndex++) {
        gSkyQuads[recordIndex].flags = recordFlags;
        if (recordIndex & 1) {
            gSkyQuads[recordIndex].palette = palette + 0x20;
            gSkyQuads[recordIndex].st[0] = 0;
            gSkyQuads[recordIndex].st[1] = 0xFF;
            gSkyQuads[recordIndex].st[2] = oddCorner2;
            gSkyQuads[recordIndex].st[3] = 0xAE00;
        } else {
            gSkyQuads[recordIndex].palette = palette;
            gSkyQuads[recordIndex].st[0] = 0;
            gSkyQuads[recordIndex].st[1] = 0xFF;
            gSkyQuads[recordIndex].st[2] = 0xFFFF;
            gSkyQuads[recordIndex].st[3] = 0xFF00;
        }
    }
    gSkyQuads[8].flags = gSkyFillColors[index] | 0x1000;
    gSkyQuads[8].palette = gSkyPalette;
    scale = 0.007914570160210132598876953125f;
    gSkyPitchScale = scale;
}

/* Draw the scrolling backdrop: an optional fill strip below the horizon and
   four pairs of 256x256 texture quads rotated by the view roll. */
void SkyDraw(s32 mode)
{
    float corners[8];
    float rollCos;
    float s;
    float pitch;
    DrawBlit *quad;
    DrawBlit *fill;
    s32 i;
    s32 row;
    s32 n;
    s16 t;
    s32 base;
    s16 tex;
    s16 x;
    s16 y;

    /* s first holds the scroll position, then the pitch sine. */
    s = (float)gCameras[gViewIndex].angle[1] * 3.5762787e-7f;
    s /= 2.0f;
    pitch = AngleSinLerp(gCameras[gViewIndex].angle[0]);
    tex = s;
    s = pitch;
    if (mode == 1) {
        n = (s * 5512.0f + gCameraRoadClearance[gViewIndex]) * 8.0f * gSkyPitchScale;
    } else if (mode == 2) {
        n = (s * 11024.0f + gCameraRoadClearance[gViewIndex]) * 4.0f * gSkyPitchScale;
    } else {
        n = (s * 63679.0f + gCameraRoadClearance[gViewIndex]) * gSkyPitchScale;
    }
    t = tex - 0x180;
    base = t & 0xFF00;
    x = base - t - 0x180;
    tex = base;
    while (tex < 0) {
        tex += 0x300;
    }
    while (tex >= 0x300) {
        tex -= 0x300;
    }
    y = n - 0x30;
    if (mode == 1) {
        if (y > 0x90) {
            y = 0x90;
        } else if (y < -0x130) {
            y = -0x130;
        }
    } else {
        if (y > 0x30) {
            y = 0x30;
        } else if (y < -0xA0) {
            y = -0xA0;
        }
    }
    s = AngleSinCosLerp(-gCameras[gViewIndex].angle[2], &rollCos);
    y -= 200;
    corners[0] = y * rollCos;
    corners[2] = s * 288.0f;
    corners[1] = corners[0] - corners[2] + 200.0f;
    corners[3] = corners[0] + corners[2] + 200.0f;
    if (corners[1] > 0.0f || corners[3] > 0.0f) {
        fill = &gSkyQuads[8];
        if (corners[1] < 0.0f) {
            corners[1] = 0.0f;
        } else if (corners[3] < 0.0f) {
            corners[3] = 0.0f;
        }
        fill->x0 = 0;
        fill->y0 = 0;
        fill->x1 = 0x200;
        fill->y1 = 0;
        fill->x2 = 0x200;
        fill->x3 = 0;
        fill->y2 = (s32)corners[3] + 2;
        fill->y3 = (s32)corners[1] + 2;
        GfxDrawSprite(fill);
    }
    for (i = 0, quad = gSkyQuads; i < 4; i++) {
        corners[0] = x;
        corners[1] = y;
        corners[2] = x + 0x100;
        corners[3] = y;
        corners[4] = x + 0x100;
        corners[5] = y + 0x100;
        corners[6] = x;
        corners[7] = y + 0x100;
        quad->x0 = (s32)(corners[0] * rollCos - corners[1] * s) + 256;
        quad->y0 = (s32)(corners[1] * rollCos + corners[0] * s) + 200;
        quad->x1 = (s32)(corners[2] * rollCos - corners[3] * s) + 256;
        quad->y1 = (s32)(corners[3] * rollCos + corners[2] * s) + 200;
        quad->x2 = (s32)(corners[4] * rollCos - corners[5] * s) + 256;
        quad->y2 = (s32)(corners[5] * rollCos + corners[4] * s) + 200;
        quad->x3 = (s32)(corners[6] * rollCos - corners[7] * s) + 256;
        quad->y3 = (s32)(corners[7] * rollCos + corners[6] * s) + 200;
        row = tex >> 8;
        quad->texture = gSkyTexture + row * 0x4D00;
        GfxDrawSprite(quad++);
        corners[1] += 256.0f;
        corners[3] += 256.0f;
        corners[5] += 256.0f;
        corners[7] += 256.0f;
        quad->x0 = (s32)(corners[0] * rollCos - corners[1] * s) + 256;
        quad->y0 = (s32)(corners[1] * rollCos + corners[0] * s) + 200;
        quad->x1 = (s32)(corners[2] * rollCos - corners[3] * s) + 256;
        quad->y1 = (s32)(corners[3] * rollCos + corners[2] * s) + 200;
        quad->x2 = (s32)(corners[4] * rollCos - corners[5] * s) + 256;
        quad->y2 = (s32)(corners[5] * rollCos + corners[4] * s) + 200;
        quad->x3 = (s32)(corners[6] * rollCos - corners[7] * s) + 256;
        quad->y3 = (s32)(corners[7] * rollCos + corners[6] * s) + 200;
        quad->texture = gSkyTexture + 0xE700;
        if (mode != 0) {
            quad->texture += (s32)(row * 13440.0f);
        }
        GfxDrawSprite(quad++);
        x += 0x100;
        tex += 0x100;
        if (tex >= 0x300) {
            tex -= 0x300;
        }
    }
}

/* Racer sound trigger. The return-0 layout comes from jump2 cross-jumping:
 * the `mode != 3 || !mask` then-block is labelled (the mode test jumps to
 * it), so it merges into the distance-fail block, and the mode branch is
 * threaded there. The distance test is `if (dist <= 9600) { ...; return 1; }
 * return 0;`, which keeps that block ahead of the play path. */

/* In mode 3, for a racer whose body is flagged in gObjFlagActive: if the
   body is a player's object, play sound `soundId` at full volume (level lowered
   by 8 or 16 for gCameraMode kinds 1 and 2); otherwise play it when the
   racer's pathDist is within reach of the nearest player
   (distances behind count double, plus 1920, up to 9600), fading with
   distance. Returns 1 when a sound was started. */
s32 SoundPlayAtRacer(s32 soundId, Racer *racer, s32 level)
{
    RacerBody *target = racer->body;
    s32 found;
    s32 i;
    float gap;
    float gap2;
    float dist;

    if (gGameMode != 3 || !(target->flags & gObjFlagActive)) {
        return 0;
    }
    found = -1;
    for (i = 0; i < gNumPlayers; i++) {
        if (target == gCameraTargets[i]) {
            found = i;
            break;
        }
    }
    if (found != -1) {
        if (gCameraMode[found] == 2) {
            level -= 16;
        } else if (gCameraMode[found] == 1) {
            level -= 8;
        }
        SoundPlayScaledForPlayer(soundId, level, 1.0f, found);
        return 1;
    }
    gap = (float)(racer->pathDist - gRacers[gPlayerRacers[0]].pathDist);
    if (gNumPlayers == 2) {
        gap2 = (float)(racer->pathDist - gRacers[gPlayerRacers[1]].pathDist);
        if (gap < gap2) {
            gap2 = gap;
        }
        gap = gap2;
    }
    dist = gap;
    if (dist < 0.0f) {
        dist *= -2.0f;
    }
    dist += 1920.0f;
    if (dist <= 9600.0f) {
        dist *= 1.04166669e-4f;
        SoundPlayScaled(soundId, level - (s32)(dist * 224.0f), (1.0f - dist) * 0.8f + 0.2f);
        return 1;
    }
    return 0;
}

/* In mode 3, find the player whose truck body is `obj` and forward `level`
   (reduced by 16 or 8 for slot states 2 and 1) to SoundPlayScaledForPlayer. */
s32 SoundPlayAtPlayerBody(s32 soundId, SceneObject *obj, s32 level)
{
    s32 slot;
    s32 i;

    if (gGameMode != 3) {
        return 0;
    }
    slot = -1;
    for (i = 0; i < gNumPlayers; i++) {
        if (obj == (SceneObject *)gRacers[gPlayerRacers[i]].body) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        return 0;
    }
    if (gCameraMode[slot] == 2) {
        level -= 16;
    } else if (gCameraMode[slot] == 1) {
        level -= 8;
    }
    SoundPlayScaledForPlayer(soundId, level, 1.0f, slot);
    return 1;
}

/* In mode 3, for an object flagged in gObjFlagActive, play sound `soundId` when its
   progress is within 9600 of the nearest player; distances behind
   the player count triple. Level and volume fall off with distance. The
   shared `fail` label reproduces the retail branch layout. */
s32 SoundPlayAtObject(s32 soundId, SceneObject *object, s32 level)
{
    float gap;
    float gap2;
    float dist;

    if (gGameMode != 3) {
        goto fail;
    }
    if (!(object->flags & gObjFlagActive)) {
        return 0;
    }
    gap = (float)(object->progress - gRacers[gPlayerRacers[0]].progress);
    if (gNumPlayers == 2) {
        gap2 = (float)(object->progress - gRacers[gPlayerRacers[1]].progress);
        if (gap < gap2) {
            gap2 = gap;
        }
        gap = gap2;
    }
    dist = gap;
    if (dist < 0.0f) {
        dist *= -3.0f;
    }
    if (!(dist < 9600.0f)) {
    fail:
        return 0;
    }
    dist *= 1.04166669e-4f;
    SoundPlayScaled(soundId, level - (s32)(dist * 224.0f), (1.0f - dist) * 0.75f + 0.25f);
    return 1;
}

/* Wrap the racer's three angles (Racer.angle: pitch, yaw, roll) into
   [-2^31, 2^31), then clamp pitch and roll to [-2^29, 2^29] (+-90 degrees). */
void RacerWrapAngles(Racer *racer)
{
    float *angle = racer->angle;
    float value;

    value = angle[0];
    if (value < -2147483648.0f) {
        angle[0] = value + 4294967296.0f;
    }
    if (angle[0] >= 2147483648.0f) {
        angle[0] = angle[0] - 4294967296.0f;
    }
    value = angle[1];
    if (value < -2147483648.0f) {
        angle[1] = value + 4294967296.0f;
    }
    if (angle[1] >= 2147483648.0f) {
        angle[1] = angle[1] - 4294967296.0f;
    }
    value = angle[2];
    if (value < -2147483648.0f) {
        angle[2] = value + 4294967296.0f;
    }
    if (angle[2] >= 2147483648.0f) {
        angle[2] = angle[2] - 4294967296.0f;
    }
    if (angle[0] < -536870912.0f) {
        angle[0] = -536870912.0f;
    }
    if (angle[0] > 536870912.0f) {
        angle[0] = 536870912.0f;
    }
    if (angle[2] < -536870912.0f) {
        angle[2] = -536870912.0f;
    }
    if (angle[2] > 536870912.0f) {
        angle[2] = 536870912.0f;
    }
}

/* For each of the gNumRacers records: refresh its track section from its
   x/z, then move its body object towards gCamera's eye x/z, limited per
   axis to 0.8 of the body model's bounds, and re-resolve the body's cell,
   remembering the previous cell when it changes. */
void RacerUpdateCells(s32 slot)
{
    s32 unset; /* passed uninitialized (retail never sets s6) */
    s32 i;
    Racer *racer;
    RacerBody *body;
    float dx;
    float dz;
    struct SceneObject *cell;
    s32 key;

    for (i = 0; i < gNumRacers; i++) {
        racer = &gRacers[i];
        racer->section = TrackSectionAt(racer->pos.x, racer->pos.z, racer->section);
        body = racer->body;
        dx = gCamera->eye.x - body->pos.x;
        dz = gCamera->eye.z - body->pos.z;
        if (dx > 0.0f) {
            if (dx > body->model->min.x * -0.8f) {
                dx = body->model->min.x * -0.8f;
            }
        } else if (dx < body->model->min.x * 0.8f) {
            dx = body->model->min.x * 0.8f;
        }
        if (dz > 0.0f) {
            if (dz > body->model->min.z * -0.8f) {
                dz = body->model->min.z * -0.8f;
            }
        } else if (dz < body->model->min.z * 0.8f) {
            dz = body->model->min.z * 0.8f;
        }
        dx += body->pos.x;
        dz += body->pos.z;
        cell = (struct SceneObject *)body->prevSlot;
        key = racer->section;
        ObjFindNearestAt(dx, dz, &key, (struct SceneObject **)&body->prevSlot, unset, slot);
        if (cell != (struct SceneObject *)body->prevSlot) {
            body->slot = (s32)cell;
        }
    }
}

/* Scale rate by the frame time; if its magnitude exceeds limit*0.0247, set
   flag in body->flags and halve it. Returns the value scaled by
   0x4E22F983 and clamped to +-683565248. */
s32 BodyAngleStep(u32 flag, float rate, RacerBody *body, float rawLimit)
{
    float step = rate * (float)gFrameTicks;
    float limit = rawLimit * 0.024680808f;

    if ((step < 0.0f) ? (limit < -step) : (limit < step)) {
        body->flags |= flag;
        step *= 0.5f;
    }
    step *= 683565248.0f;
    if (step > 683565248.0f) {
        step = 683565248.0f;
    } else if (step < -683565248.0f) {
        step = -683565248.0f;
    }
    return (s32)step;
}

/* Copy a racer's state into its body record (called from RacerUpdateWheels):
   position, wheel heights, two BodyAngleStep adjustments (front and rear
   wheel pairs), the four wheel world positions (into gWheel0WorldPos,
   gWheel1WorldPos, gWheelPos2 and gWheelPos3), pitch and roll angles via
   AngleAtan2Lerp using gBodyScratchVec as scratch, and the wheel centroid.
   pitch/yaw/roll are probable names. */
void RacerSyncBody(Racer *racer, RacerBody *body)
{
    RacerParams *params = racer->params;
    float spin;

    body->steerAngle = racer->steer * 3.0f * params->steerRange;
    body->pos.x = racer->pos.x;
    body->pos.y = racer->pos.y;
    body->pos.z = racer->pos.z;
    body->wheel[0].y = racer->wheel[0].localY;
    body->wheel[1].y = racer->wheel[1].localY;
    body->wheel[2].y = racer->wheel[2].localY;
    body->wheel[3].y = racer->wheel[3].localY;
    body->flags &= ~0x300000;
    gCurRacerParams = params;
    spin = (racer->wheel[0].spin + racer->wheel[1].spin) * 0.5f;
    body->frontSpin -= BodyAngleStep(0x200000, spin, body, body->frontY);
    spin = (racer->wheel[2].spin + racer->wheel[3].spin) * 0.5f;
    if ((racer->wheel[2].flags | racer->wheel[3].flags) & 0x10) {
        if (racer->flags & 2) {
            gRearPitchGain = 6.25f;
        } else {
            spin *= 6.0f;
        }
    }
    if (racer->flags & 2) {
        if ((gRearPitchGain -= 0.25f) < 1.0f) {
            gRearPitchGain = 1.0f;
        }
        spin *= gRearPitchGain;
    }
    body->rearSpin -= BodyAngleStep(0x100000, spin, body, body->rearY);
    gCurWheel = &racer->wheel[0];
    gWheel0WorldPos.x = gCurWheel->worldPos.x;
    gWheel0WorldPos.y = gCurWheel->groundHeight;
    gWheel0WorldPos.z = gCurWheel->worldPos.z;
    gCurWheel = &racer->wheel[1];
    gWheel1WorldPos.x = gCurWheel->worldPos.x;
    gWheel1WorldPos.y = gCurWheel->groundHeight;
    gWheel1WorldPos.z = gCurWheel->worldPos.z;
    gCurWheel = &racer->wheel[2];
    gWheelPos2.x = gCurWheel->worldPos.x;
    gWheelPos2.y = gCurWheel->groundHeight;
    gWheelPos2.z = gCurWheel->worldPos.z;
    gCurWheel = &racer->wheel[3];
    gWheelPos3.x = gCurWheel->worldPos.x;
    gWheelPos3.y = gCurWheel->groundHeight;
    gWheelPos3.z = gCurWheel->worldPos.z;
    gBodyScratchVec.x = ((gWheel0WorldPos.x + gWheel1WorldPos.x) - (gWheelPos2.x + gWheelPos3.x)) * 0.5f;
    gBodyScratchVec.y = ((gWheel0WorldPos.y + gWheel1WorldPos.y) - (gWheelPos2.y + gWheelPos3.y)) * 0.5f;
    gBodyScratchVec.z = ((gWheel0WorldPos.z + gWheel1WorldPos.z) - (gWheelPos2.z + gWheelPos3.z)) * 0.5f;
    gBodyScratchVec.x = gBodyScratchVec.x * gBodyScratchVec.x;
    gBodyScratchVec.z = gBodyScratchVec.z * gBodyScratchVec.z;
    gBodyScratchVec.x = sqrtf(gBodyScratchVec.x + gBodyScratchVec.z);
    body->chassisAngle[0] = AngleAtan2Lerp(gBodyScratchVec.y, gBodyScratchVec.x);
    gBodyScratchVec.x = gWheel1WorldPos.x - gWheel0WorldPos.x;
    gBodyScratchVec.y = gWheel1WorldPos.y - gWheel0WorldPos.y;
    gBodyScratchVec.z = gWheel1WorldPos.z - gWheel0WorldPos.z;
    gBodyScratchVec.x = gBodyScratchVec.x * gBodyScratchVec.x;
    gBodyScratchVec.z = gBodyScratchVec.z * gBodyScratchVec.z;
    gBodyScratchVec.x = sqrtf(gBodyScratchVec.x + gBodyScratchVec.z);
    body->chassisAngle[2] = AngleAtan2Lerp(gBodyScratchVec.y, gBodyScratchVec.x);
    body->chassisAngle[1] = body->angle[1];
    body->chassisPos.x = (gWheel0WorldPos.x + gWheel1WorldPos.x + gWheelPos2.x + gWheelPos3.x) * 0.25f;
    body->chassisPos.y = (gWheel0WorldPos.y + gWheel1WorldPos.y + gWheelPos2.y + gWheelPos3.y) * 0.25f;
    body->chassisPos.z = (gWheel0WorldPos.z + gWheel1WorldPos.z + gWheelPos2.z + gWheelPos3.z) * 0.25f;
}

/* AiAutoShift takes a plain control block; the pad blocks are volatile
   here only (cast at the call, same address passed). */
/* Per-frame player input: with pad control on (flag 0x40000000) and the race
   started, read the H-shifter buttons into a gear (flags 0x400/0x2000 on down/up
   shifts) or let AiAutoShift choose; then fill the player's link packet (header,
   time and random index, racer flags, init mask and the controls). */
void PlayerUpdateInput(s32 player)
{
    Racer *racer = &gRacers[gPlayerRacers[player]];
    s32 pad = RacerPlayerIndex(racer);
    s32 shifter;
    s32 slot;
    u32 head;

    if (racer->flags & 0x40000000) {
        if (gRaceStarted != 0) {
            if (racer->flags & 0x20000000) {
                if (gPadControls[pad].gear != 0) {
                    gPrevGear = gPadControls[pad].gear;
                }
                shifter = gPadInput[pad] & 0x3C00;
                if (gShifterInverted != 0) {
                    shifter ^= 0x3C00;
                }
                switch (shifter) {
                case 0x2000:
                    gPadControls[pad].gear = 1;
                    break;
                case 0x1000:
                    gPadControls[pad].gear = 2;
                    break;
                case 0x800:
                    gPadControls[pad].gear = 3;
                    break;
                case 0x400:
                    gPadControls[pad].gear = 4;
                    break;
                default:
                    gPadControls[pad].gear = 0;
                    break;
                }
                if (gPrevGear != 0 && gPadControls[pad].gear != 0) {
                    if (gPadControls[pad].gear < gPrevGear) {
                        racer->shiftBoostTimer = 30;
                        racer->flags |= 0x400;
                    } else if (gPrevGear < gPadControls[pad].gear) {
                        racer->flags |= 0x2000;
                    }
                }
            } else {
                AiAutoShift(racer, (RacerControls *)&gPadControls[pad]);
            }
        } else {
            gPrevGear = 0;
            gPadControls[pad].gear = 0;
            gRearPitchGain = 1.0f;
        }
    }
    slot = racer->slot;
    gLinkPackets[slot].header = gLinkHeaderFlags | (gGameMode << 4) | 3;
    if (gLocalRaceStarted != 0) {
        gLinkPackets[slot].header = gLinkHeaderFlags | (gGameMode << 4) | 0x103;
    }
    if (gTimeUpLocal != 0) {
        gLinkPackets[slot].header |= 0x800;
    }
    if (gRaceTimeUp != 0) {
        gLinkPackets[slot].header |= 0x200;
    }
    gLinkPackets[slot].timeRand = (gRaceTimeLeft << 16) | gRandIndex;
    gLinkPackets[slot].racerFlags = racer->flags;
    gLinkPackets[slot].initMask = gRacerInitMask;
    if (racer->flags & 0x40000000) {
        gLinkPackets[slot].controls = gPadControls[pad];
    } else {
        gLinkPackets[slot].controls = *(RacerControls *)&racer->steer; /* one block copy, as retail */
    }
    gLinkInitMask = 0;
}

/* Link-play host task: runs PlayerUpdateInput for each local player, then, while
   a link session is active (gLinkSession), scans the player slots: drops
   players whose link bit vanished from gLinkPresentMask (ending the session when
   fewer than two remain), adopts the highest active slot's settings, and
   counts slots flagged 0x100/0x800/0x200 into the all-ready flags
   gRaceStarted, gTimeUpAll and gRaceEndReady. When gTimeUpAll is set it starts
   task RaceEndCountdownTask. */
void RaceInputTask(void)
{
    s32 ready = 0;
    s32 fast = 0;
    s32 done = 0;
    s32 best;
    s32 i;
    s32 j;
    s32 flags;
    s32 slot;
    s32 bit;
    s32 header;
    Racer *racer;
    RaceLinkPacket *packet;
    RaceCountdownTask *task;

    if (gRaceTimeLeft != 0 && gTimeUpLocal != 0) {
        gTimeUpLocal = 0;
    }
    for (i = 0; i < gNumPlayers; i++) {
        PlayerUpdateInput(i);
    }
    if (gLinkDisabled == 0) {
        best = gLinkSlot;
        gLinkSyncTimeLeft = gRaceTimeLeft;
        LinkSendStub();
        gLinkHeaderFlags &= ~0x400;
    }
    if (gLinkSession != 0) {
        if (gLinkDisabled != 0) {
            ArcadeStubCount(AUDIT_LOST_LINKS);
            gLinkSession = 0;
            gNumHumanRacers = 1;
            gHudRacerCount = gNumRacers;
            for (i = 0; i < gNumRacers; i++) {
                racer = &gRacers[i];
                if ((racer->flags & 3) == 1) {
                    ArcadeStubCount(AUDIT_LOST_LINKED_PLAYERS);
                    racer->flags &= 0x3FFFFFFE; racer->controlFunc = racer->defaultControlFunc = AiControl;
                    if (gMarkers[racer->slot] != 0) {
                        ObjFree(gMarkers[racer->slot]);
                        gMarkers[racer->slot] = 0;
                    }
                }
                racer->flags &= ~4;
            }
            gRaceStarted = gLocalRaceStarted;
            gRaceEndReady = gRaceTimeUp;
        } else {
            for (i = 0; i < gNumRacers; i++) {
                racer = &gRacers[i];
                flags = racer->flags;
                if (!(flags & 1)) {
                    continue;
                }
                slot = racer->slot;
                bit = 1 << slot;
                if (!(gLinkPresentMask & bit)) {
                    if (gLinkSlotMask & bit) {
                        gLinkSlotMask &= ~bit;
                        gLinkPlayerCount--;
                        ArcadeStubCount(AUDIT_LOST_LINKED_PLAYERS);
                        racer->flags &= 0x3FFFFFFE; racer->controlFunc = racer->defaultControlFunc = AiControl;
                        if (gMarkers[racer->slot] != 0) {
                            ObjFree(gMarkers[racer->slot]);
                            gMarkers[racer->slot] = 0;
                        }
                        if (!(gLinkPresentMask & ~bit)) {
                            gLinkDisabled |= 2;
                        }
                        gHudRacerCount = --gNumHumanRacers;
                        if (gNumHumanRacers < 2) {
                            ArcadeStubCount(AUDIT_LOST_LINKS);
                            gLinkSession = 0;
                            gNumHumanRacers = 1;
                            gHudRacerCount = gNumRacers;
                            gRaceStarted = gLocalRaceStarted;
                            gRaceEndReady = gRaceTimeUp;
                            for (j = 0; j < gNumRacers; j++) {
                                racer = &gRacers[j];
                                racer->flags &= ~4;
                            }
                        }
                    }
                } else if (flags < 0) {
                    packet = (RaceLinkPacket *)(slot * sizeof(RaceLinkPacket) + (u32)gLinkPackets); /* retail adds the base after the scaled slot (&gLinkPackets[slot] differs) */
                    if ((packet->header & 0xF) == 3 && (gLinkSlotMask & bit)) {
                        if (best < slot) {
                            best = slot;
                            gRandIndex = packet->timeRand & gLow16Mask;
                            gRaceTimeLeft = packet->timeRand >> 16;
                            gGameMode = (packet->header & 0xF0) >> 4;
                        }
                        if (!(racer->flags & 2) && (gLinkPackets[racer->slot].header & 0x400)) {
                            TaskCreateRaw(RadioNextTask, 0x2800);
                        }
                        header = gLinkPackets[racer->slot].header;
                        ready += (header & 0x100) > 0;
                        fast += (header & 0x800) > 0;
                        done += (header & 0x200) > 0;
                    }
                    if (racer->flags & 0x40000000) {
                        if (racer->controlFunc != 0) {
                            racer->controlFunc(racer);
                        }
                    }
                    if (racer->flags & 0x200) {
                        racer->throttle = 0;
                    }
                }
            }
            gRaceStarted = ready == gLinkPlayerCount;
            gTimeUpAll = fast == gLinkPlayerCount;
            gRaceEndReady = done == gLinkPlayerCount;
            goto end; /* the scan ran the link racers' controls; a structured form needs a second test */
        }
    }
    for (i = 0; i < gNumPlayers; i++) {
        racer = &gRacers[gPlayerRacers[i]];
        if (racer->flags & 0x40000000) {
            if (racer->controlFunc != 0) {
                racer->controlFunc(racer);
            }
        }
        if (racer->flags & 0x200) {
            racer->throttle = 0;
        }
    }
end:
    if (gTimeUpAll != 0) {
        task = TaskCreate(RaceEndCountdownTask, 0x801);
        if (task != 0) {
            task->timer = 180;
            gTimeUpAll = 0;
            gTimeUpLocal = 0;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}

/* Link-play slot task: publishes this machine's state in its gLinkPackets
   slot, then scans the four slots: drops slots that disappeared (mask in
   gLinkPresentMask) from gLinkSlotMask, adopts the highest active slot's settings,
   counts slots flagged 0x100/0x200 (all-ready flags gRaceStarted and
   gRaceEndReady) and waiting slots, keeps task HudJoinNowStep running while
   any slot waits, and aborts to the menu when a slot reports state 5. */
void LinkWaitTask(void)
{
    s32 waiting = 0;
    s32 ready = 0;
    s32 done = 0;
    s32 cur;
    s32 i;
    s32 mask;
    u32 state;
    RaceJoinTask *task;

    if (gLinkDisabled != 0) {
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    cur = gLinkSlot;
    gLinkPackets[cur].header = 7;
    if (gLocalRaceStarted != 0) {
        gLinkPackets[cur].header = 263;
    }
    if (gRaceTimeUp != 0) {
        gLinkPackets[cur].header |= 0x200;
    }
    gLinkPackets[cur].timeRand = (gRaceTimeLeft << 16) | gRandIndex;
    gLinkSyncTimeLeft = gRaceTimeLeft;
    LinkSendStub();
    for (i = 3, mask = 8; i >= 0; i--, mask >>= 1) {
        if (!(gLinkPresentMask & mask)) {
            if (gLinkSlotMask & mask) {
                gLinkSlotMask &= ~mask;
                gLinkPlayerCount--;
            }
            continue;
        }
        state = gLinkPackets[i].header & 0xF;
        if (state == 7) {
            if (gLinkSlotMask & mask) {
                if (cur < i) {
                    cur = i;
                    gRaceTimeLeft = LINK_PACKET_TIME(&gLinkPackets[i]);
                    gRandIndex = gLinkPackets[i].timeRand & gLow16Mask;
                }
                ready += (s32)(gLinkPackets[i].header & 0x100) > 0;
                done += (s32)(gLinkPackets[i].header & 0x200) > 0;
            }
        } else {
            if (gLinkSlotMask & mask) {
                gLinkSlotMask &= ~mask;
                gLinkPlayerCount--;
            }
            if (state == 5) {
                TaskKillClass(2048, 2048);
                TaskKillClass(2560, 2560);
                TaskCreateRaw(LinkStubTask, 17);
                ClockStop();
                GfxFullScreenQuad();
                gModeChangeCode = 8;
                gFrameFunc = gFrameFuncDefault;
                TaskSetNext(gCurrentTask->callback, -1);
                return;
            }
        }
        waiting += state < 2;
    }
    gRaceStarted = ready == gLinkPlayerCount;
    gRaceEndReady = done == gLinkPlayerCount;
    gLinkInitMask = gRacerInitMask;
    task = TaskFind(HudJoinNowStep);
    if (task != 0) {
        if (waiting == 0) {
            TaskKill(task);
        } else {
            task->players = waiting + gLinkPlayerCount;
        }
    } else if (waiting != 0) {
        task = TaskFind(DemoExitTask);
        if (task != 0) {
            TaskKill(task);
        }
        task = TaskCreate(HudJoinNowStep, 0x8800);
        if (task != 0) {
            task->blink = 20;
        }
        task->players = waiting + gLinkPlayerCount;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}

/* Load the racer's controls from its gLinkPackets slot (setting unkE0 to
   -0.363 first when the slot's gear is above the racer's), merge the slot's
   racer flags (0x10002400 bits) and init mask, clamp steer to [-1, 1] and
   throttle, brake to [0, 1], then scale steer by gLinkSteerBase +/- (1 - gLinkSteerBase) * steer. */
void RacerControlFromLink(Racer *racer)
{
    float k;

    if (!(racer->flags & 0x20000000) && racer->gear != 0) {
        if (gLinkPackets[racer->slot].controls.gear != 0 && racer->gear < gLinkPackets[racer->slot].controls.gear) {
            racer->longAccel = -0.36300004f;
        }
    }
    *(RacerControls *)&racer->steer = gLinkPackets[racer->slot].controls; /* one block copy, as retail */
    racer->flags |= gLinkPackets[racer->slot].racerFlags & 0x10002400;
    gLinkInitMask |= gLinkPackets[racer->slot].initMask;
    if (racer->steer < -1.0f) {
        racer->steer = -1.0f;
    }
    if (racer->throttle < 0.0f) {
        racer->throttle = 0.0f;
    }
    if (racer->brake < 0.0f) {
        racer->brake = 0.0f;
    }
    if (racer->steer > 1.0f) {
        racer->steer = 1.0f;
    }
    if (racer->throttle > 1.0f) {
        racer->throttle = 1.0f;
    }
    if (racer->brake > 1.0f) {
        racer->brake = 1.0f;
    }
    if (racer->steer < 0.0f) {
        k = gLinkSteerBase - (1.0f - gLinkSteerBase) * racer->steer;
    } else {
        k = gLinkSteerBase + (1.0f - gLinkSteerBase) * racer->steer;
    }
    racer->steer *= k;
}

/* CPU steering: aims at the outer edge point three points behind
 * prevPathPoint on the left or right edge (by roadPos), converts the heading
 * error to degrees, wraps it to +-180, scales by 1/steerRange and blends it into
 * the steering value. Also resets throttle/brake and handles the respawn flags. */
void RacerAutoSteer(Racer *racer)
{
    s32 id = RacerPlayerIndex(racer);
    s32 i;
    s32 ang;
    float *pt;
    u32 base; /* the edge as an address: headingErr TrackXZ pointer swaps the addu operands */
    float headingErr;
    float steer;

    racer->throttle = 1.0f;
    racer->brake = 0.0f;
    racer->gear = -1;
    if (racer->forwardSpeed > 0.0f || racer->controlTimer < 10) {
        racer->brake = 0.4f;
        if (racer->controlTimer < 10) {
            racer->throttle = 0.0f;
        }
    }
    i = racer->prevPathPoint - 3;
    if (i < 0) {
        i = 0;
    }
    racer->grip[0] = 1.0f;
    racer->grip[1] = 1.0f;
    if (racer->roadPos < 0.5f) {
        base = (u32)racer->path->outerLeft;
    } else {
        base = (u32)racer->path->outerRight;
    }
    pt = (float *)(i * 8 + base);
    gBodyScratchVec.x = pt[0] - racer->pos.x;
    gBodyScratchVec.z = pt[1] - racer->pos.z;
    ang = AngleAtan2Lerp(gBodyScratchVec.x, gBodyScratchVec.z) - 0x80000000;
    headingErr = racer->body->angle[1] - ang;
    headingErr *= 8.38190317e-08f;
    if (headingErr > 180.0f) {
        headingErr -= 360.0f;
    } else if (headingErr < -180.0f) {
        headingErr += 360.0f;
    }
    headingErr *= 11930465.0f;
    steer = headingErr * FloatRecipSafe(racer->params->steerRange);
    if (steer > 1.0f) {
        steer = 1.0f;
    } else if (steer < -1.0f) {
        steer = -1.0f;
    }
    racer->steer = racer->steer * 0.8f + steer * 0.2f;
    if (racer->controlTimer == 0 || (racer->flags & 0x38)) {
        racer->controlFunc = racer->defaultControlFunc;
        racer->flags |= (racer->flags & 0x80000000) >> 1;
        if (racer->flags & 2) {
            gPadEnableMask |= 0x40000000;
            gPadInputPressed[id] &= ~0x40000000;
        }
    }
}

/* Nitro button for player index: when the racer can take a nitro (RacerRequestNitro),
   play sound 0x123 in the player's slots. Player 2 does nothing in a one-player game. */
void PlayerNitroButton(u32 player)
{
    u32 skip = (gNumPlayers == 1) & (player == 1);
    if (!skip) {
        Racer *racer = &gRacers[gPlayerRacers[player]];
        if (RacerRequestNitro(racer)) SoundPlayScaledForPlayer(0x123, 0xEF, 1.0f, player);
    }
}

/* Unless the racer is flagged 8, mark it 0x10000000 once it holds a nitro
   and report whether its nitro timer has run out. */
s32 RacerRequestNitro(Racer *racer)
{
    if (racer->flags & 8) {
        return 0;
    }
    if (racer->nitroCount <= 0) {
        return 0;
    }
    racer->flags |= 0x10000000;
    return racer->nitroTimer == 0;
}

/* Use one nitro: start or extend nitroTimer (180 or 360 frames). */
void RacerStartNitro(Racer *racer)
{
    u32 timer;
    if (racer->flags & 2) ArcadeStubCount(AUDIT_NITROS_USED);
    racer->flags = (racer->flags | 0x1000) & ~0x10000000;
    racer->nitroCount--;
    timer = racer->nitroTimer;
    if (!timer) {
        float torque, boost, grip;
        if (racer->flags & 0x1000000) racer->nitroTimer = 360;
        else racer->nitroTimer = 180;
        torque = racer->torqueScale + 0.67f;
        boost = racer->boost + 0.3f;
        grip = racer->gripScale - 0.15f;
        racer->torqueScale = torque;
        racer->boost = boost;
        racer->gripScale = grip;
        racer->driveRatio = RacerDriveRatioAddTopSpeed(racer, 39.11111068725586f);
    } else {
        racer->nitroTimer = timer + ((racer->flags & 0x1000000) ? 360 : 180);
    }
    RumbleRacerNitro(racer, racer->nitroTimer);
    gNitroCamFrames = 15;
}

/* Return the racer's driveRatio scaled so that its top speed (as in RacerTopSpeed:
   rearY * 13.96 / (top gear ratio * driveRatio)) rises by speedGain; caches the
   params and body in gCurRacerParams/gCurRacerBody. */
float RacerDriveRatioAddTopSpeed(Racer *racer,float speedGain)
{
    RacerBody *body=racer->body;
    RacerParams *params=racer->params;
    float base=body->rearY*13.962634086608887f;
    float gearTerm=speedGain*params->gearRatio[3]*racer->driveRatio;
    float result;
    gCurRacerParams=params;
    gCurRacerBody=body;
    result=FloatRecipSafe(gearTerm+base);
    return racer->driveRatio*base*result;
}

/* Top speed in top gear: rearY * 13.96 / (gearRatio[3] * driveRatio); caches the
   params and body in gCurRacerParams/gCurRacerBody. */
float RacerTopSpeed(Racer *racer)
{
    RacerParams *params = racer->params;
    RacerBody *body = racer->body;
    float gearTerm = params->gearRatio[3] * racer->driveRatio;
    float scale = body->rearY * 13.962634f;

    gCurRacerParams = params;
    gCurRacerBody = body;
    return scale * FloatRecipSafe(gearTerm);
}

/* Publish racer->params and racer->body to globals; return
 * FloatRecipSafe(body->rearY * 13.962634f) wheelTerm by
 * params->gearRatio[3] * racer->driveRatio. */
float RacerRpmPerSpeed(Racer *racer)
{
    RacerBody *body = racer->body;
    float wheelTerm = body->rearY * 13.962634f;
    gCurRacerParams = racer->params;
    gCurRacerBody = body;
    return FloatRecipSafe(wheelTerm) * (gCurRacerParams->gearRatio[3] * racer->driveRatio);
}

/* Heading difference in degrees (wrapped to [-180, 180]) between the
   direction from prevPathPoint to pathPoint (midpoints of the two edge
   lists) and racer->angle[1] (yaw, 2^32 units per turn). */
float RacerTrackHeadingDiff(Racer *racer)
{
    float diff;

    gXformVertsPtr->x = ((gPathEdgeA[racer->pathPoint].x + gPathEdgeB[racer->pathPoint].x)
                     - (gPathEdgeA[racer->prevPathPoint].x + gPathEdgeB[racer->prevPathPoint].x)) * 0.5f;
    gXformVertsPtr->z = ((gPathEdgeA[racer->pathPoint].z + gPathEdgeB[racer->pathPoint].z)
                     - (gPathEdgeA[racer->prevPathPoint].z + gPathEdgeB[racer->prevPathPoint].z)) * 0.5f;
    diff = AngleAtan2(gXformVertsPtr->x, gXformVertsPtr->z);
    diff = (diff - racer->angle[1]) * 8.38190317e-08f;
    if (diff < -180.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    return diff;
}

/* Start the task matching slot state gCameraModeChoice[slot] (state 4 is handled
   directly), then set gPadEnableMask flags unless the player's racer has flag 8. */
void RacerRestoreCameraMode(Racer *racer)
{
    s32 slot = RacerPlayerIndex(racer);
    CameraViewTask *task;

    switch (gCameraModeChoice[slot]) {
    case 0:
        task = TaskCreateRaw(CameraPickMode0Task, 0xC00);
        task->view = slot;
        break;
    case 2:
        task = TaskCreateRaw(CameraPickMode2Task, 0xC00);
        task->view = slot;
        break;
    case 4:
        CameraForceMode4(slot);
        break;
    default:
        task = TaskCreateRaw(CameraPickMode1Task, 0xC00);
        task->view = slot;
        break;
    }
    if (!(gRacers[gPlayerRacers[slot]].flags & 8)) {
        gPadEnableMask |= 0x40700000;
    }
}

/* Start a spin-out: spinAngle is the heading error to the track, turned the way the
   racer is already rotating, plus (turns - 1) full turns; for a player also start
   CameraMode4Task and switch some pad input off. */
void RacerStartSpinOut(Racer *racer, s32 turns)
{
    s32 player = RacerPlayerIndex(racer);
    float angle;

    racer->flags |= 0x10;
    angle = RacerTrackHeadingDiff(racer);
    racer->spinAngle = angle;
    if ((racer->angVel.y < 0.0f) != (angle < 0.0f)) {
        float magnitude = angle;

        if (angle < 0.0f) {
            magnitude = -angle;
        }
        racer->spinAngle = magnitude;
    } else {
        if (!(angle < 0.0f)) {
            angle = -angle;
        }
        racer->spinAngle = angle;
    }
    racer->spinAngle -= (float)(turns - 1) * 360.0f;
    if (racer->flags & 2) {
        PlayerTask *task = TaskCreateRaw(CameraMode4Task, 0xC00);

        task->player = player;
        gPadEnableMask &= 0xBF8FFFFF;
    }
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Crash setup (flipping variant): like RacerStartRoll, derives a tumble
   strength from vertical speed (vel.y) and wheel sink, sets the roll rate toward
   the nearest rollTurns*360 degrees (angVel.x), a randomly signed pitch rate (angVel.z)
   and the target roll (spinAngle), then switches the racer to the crash
   handler RacerCrashPhysics and, for human racers, starts CameraMode1Task. */
void RacerStartFlip(Racer *racer, s32 rollTurns, s32 pitchTurns)
{
    struct RacerBody *obj = racer->body;
    float strength;
    float min;
    float v;
    float ang;
    s32 i;
    s32 player;

    if (racer->vel.y > 0.0f) {
        strength = (racer->vel.y + racer->vel.y) * 1.21212113f;
    } else {
        strength = 0.0f;
    }
    min = gFltMaxFlip;
    for (i = 0; i < 4; i++) {
        v = racer->wheel[i].worldPos.y - racer->wheel[i].groundHeight;
        if (v < min) {
            min = v;
        }
    }
    v = 0.0f;
    while (v < min) {
        strength += 1.0f;
        v += 0.825000048f;
        min -= v;
    }
    strength = FloatRecipSafe(strength - 20.0f);
    ang = (obj->angle[0] - obj->chassisAngle[0]) * 8.381903e-8f;
    if (ang < -180.0f) {
        ang += 360.0f;
    }
    if (ang > 180.0f) {
        ang -= 360.0f;
    }
    ang += rollTurns * 360.0f;
    if (ang < 0.0f) {
        ang += 22.5f;
    } else {
        ang -= 22.5f;
    }
    racer->angVel.x = ang * 0.017453292f * strength;
    if (RandSigned() < 0.0f)
        v = -1.0f;
    else v = 1.0f;
    ang = obj->angle[2] * -0.75f * 1.4629181e-9f;
    racer->angVel.z = (ang + pitchTurns * v * 2.0f * 3.1415927f) * strength;
    if (rollTurns >= 0) {
        racer->spinAngle = -((rollTurns - 1) * 360.0f);
    } else {
        racer->spinAngle = -((-rollTurns - 1) * 360.0f);
    }
    racer->physicsFunc = RacerCrashPhysics;
    racer->flags |= 0x20;
    if (racer->flags & 2) {
        player = RacerPlayerIndex(racer);
        gAnnouncerEvents |= 0x2000;
        if (gCameraMode[player] == 0) {
            ((CameraViewTask *)TaskCreateRaw(CameraMode1Task, 0xC00))->view = player;
        }
        gPadEnableMask &= 0xBF8FFFFF;
    }
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* Crash setup (rolling variant): derives a tumble strength from the
   racer's vertical speed (vel.y) and how far the wheels sank, then sets the roll
   rate (angVel.x, toward the nearest rollTurns*360 degrees with a random direction),
   the pitch rate (angVel.z) and the target roll (spinAngle), and switches the
   racer to the crash handler RacerCrashPhysics. See also RacerStartFlip. */
void RacerStartRoll(Racer *racer, s32 rollTurns, s32 pitchTurns)
{
    struct RacerBody *obj = racer->body;
    float strength;
    float min;
    float v;
    float ang;
    s32 i;
    s32 player;

    if (racer->vel.y > 0.0f) {
        strength = (racer->vel.y + racer->vel.y) * 1.21212113f;
    } else {
        strength = 0.0f;
    }
    min = gFltMaxRoll;
    for (i = 0; i < 4; i++) {
        v = racer->wheel[i].worldPos.y - racer->wheel[i].groundHeight;
        if (v < min) {
            min = v;
        }
    }
    v = 0.0f;
    while (v < min) {
        strength += 1.0f;
        v += 0.825000048f;
        min -= v;
    }
    strength = FloatRecipSafe(strength - 20.0f);
    ang = (obj->angle[0] - obj->chassisAngle[0]) * 8.381903e-8f;
    if (ang < -180.0f) {
        ang += 360.0f;
    }
    if (ang > 180.0f) {
        ang -= 360.0f;
    }
    if (RandSigned() < 0.0f)
        v = -1.0f;
    else v = 1.0f;
    ang += rollTurns * v * 360.0f;
    if (ang < 0.0f) {
        ang += 22.5f;
    } else {
        ang -= 22.5f;
    }
    racer->angVel.x = ang * 0.017453292f * strength;
    if (RandSigned() < 0.0f)
        v = -1.0f;
    else v = 1.0f;
    ang = obj->angle[2] * -0.75f * 1.4629181e-9f;
    racer->angVel.z = (ang + pitchTurns * v * 2.0f * 3.1415927f) * strength;
    racer->spinAngle = -((rollTurns - 1) * 360.0f);
    racer->physicsFunc = RacerCrashPhysics;
    racer->flags |= 0x20;
    if (racer->flags & 2) {
        player = RacerPlayerIndex(racer);
        if (gCameraMode[player] == 0) {
            ((CameraViewTask *)TaskCreateRaw(CameraMode1Task, 0xC00))->view = player;
        }
        gPadEnableMask &= 0xBF8FFFFF;
    }
}

/* Set racer flag 0x01000000 when steer, throttle and brake are all above
   0.95. */
void RacerCheckFullInput(Racer *racer)
{
    if (racer->steer > 0.95f && racer->throttle > 0.95f && racer->brake > 0.95f) {
        racer->flags |= 0x01000000;
    }
}

/* Racer ground-physics step (9,708 bytes). Matching notes:
 * - i is both the wheel-count loop index and the sub-step counter (s5).
 * - Per-wheel flag shift through a u32 temp (k = (flags & 0x80000000) >> 1).
 * - The per-step counter resets go in counter order (B48, 47C, C2D8).
 * - gRacerForce.y accumulates the vertical force; gLocalVel is a RacerVec3;
 *   gBodyTorque.z and gRacerGroundNormal.y are read through their records.
 * - Second axle block: `c = p->cgHeight; c *= p->frontGrip; f = c * cos;` -- the
 *   reassignment of c drops the cgHeight load from CSE, so the later
 *   `f = p->cgHeight * p->rearGrip * cos` reloads it as retail does; f is reused for
 *   both axle products.
 * - All four suspension heights use frontZ (retail reads 0x6C for the
 *   rear wheels as well). */

/* Racer physics step on the ground: gPhysicsSubsteps sub-steps of wheel contact,
   engine, axle forces, friction, suspension and orientation. */
void RacerPhysicsPreRace(Racer *racer)
{
    s32 i;
    u32 k;
    float a;
    float b;
    float c;
    float d;
    float e;
    float f;
    float g;

    gWheelsDown = 0;
    gFrontWheelsDown = 0;
    gRearContacts = 0;
    gCurRacerParams = racer->params;
    gCurRacerBody = racer->body;
    for (i = 0; i < 4; i++) {
        gCurWheel = &racer->wheel[i];
        if (gCurWheel->flags & 0x80000000) {
            gWheelsDown++;
            if (i < 2) {
                gFrontWheelsDown++;
            } else {
                gRearContacts++;
            }
        }
    }
    gCurRacerMtx = &gRacerMatrices[racer->index];
    gCurRacerInvMtx = &gRacerInvMtx[racer->index];
    RacerCheckFullInput(racer);
    for (i = gPhysicsSubsteps; i > 0; i--) {
        racer->steerAngle = racer->steer * gCurRacerParams->steerRange * 4.0f;
        racer->flags |= 0x10000;
        gCurWheel = &racer->wheel[0];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gPrevContacts = gWheelsDown;
        gWheelsDown = 0;
        gPrevFrontContacts = gFrontWheelsDown;
        gFrontWheelsDown = 0;
        gRearWheelsDownPrev = gRearContacts;
        gRearContacts = 0;
        gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring - gCurRacerParams->frontMass * 1.1f * gCurRacerInvMtx->m[1][1];
        a = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass);
        if (a > 0.0f) {
            a *= gCurRacerParams->frontBump;
        } else {
            a *= gCurRacerParams->frontRebound;
        }
        gCurWheel->compression += a;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= ~0x10000;
        }
        g = gCurWheel->groundHeight;
        if (gCurWheel->worldPos.y <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->worldPos.y - g;
            gCurWheel->suspLen += a;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
                gCurWheel->flags |= 2;
                if (racer->angVel.x < 0.0f) {
                    racer->angVel.x = 0.0f;
                }
                if (racer->angVel.z > 0.0f) {
                    racer->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gFrontWheelsDown++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &racer->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring - gCurRacerParams->frontMass * 1.1f * gCurRacerInvMtx->m[1][1];
        a = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass);
        if (a > 0.0f) {
            a *= gCurRacerParams->frontBump;
        } else {
            a *= gCurRacerParams->frontRebound;
        }
        gCurWheel->compression += a;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= ~0x10000;
        }
        g = gCurWheel->groundHeight;
        if (gCurWheel->worldPos.y <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->worldPos.y - g;
            gCurWheel->suspLen += a;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
                gCurWheel->flags |= 2;
                if (racer->angVel.x < 0.0f) {
                    racer->angVel.x = 0.0f;
                }
                if (racer->angVel.z < 0.0f) {
                    racer->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gFrontWheelsDown++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &racer->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring - gCurRacerParams->rearMass * 1.1f * gCurRacerInvMtx->m[1][1];
        a = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass);
        if (a > 0.0f) {
            a *= gCurRacerParams->rearBump;
        } else {
            a *= gCurRacerParams->rearRebound;
        }
        gCurWheel->compression += a;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= ~0x10000;
        }
        g = gCurWheel->groundHeight;
        if (gCurWheel->worldPos.y <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->worldPos.y - g;
            gCurWheel->suspLen += a;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
                gCurWheel->flags |= 2;
                if (racer->angVel.x > 0.0f) {
                    racer->angVel.x = 0.0f;
                }
                if (racer->angVel.z > 0.0f) {
                    racer->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gRearContacts++;
            gCurWheel->flags |= 0x80000000;
        }

        gCurWheel = &racer->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring - gCurRacerParams->rearMass * 1.1f * gCurRacerInvMtx->m[1][1];
        a = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass);
        if (a > 0.0f) {
            a *= gCurRacerParams->rearBump;
        } else {
            a *= gCurRacerParams->rearRebound;
        }
        gCurWheel->compression += a;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= ~0x10000;
        }
        g = gCurWheel->groundHeight;
        if (gCurWheel->worldPos.y <= g + 5.344f) {
            g -= 5.344f;
            a = gCurWheel->worldPos.y - g;
            gCurWheel->suspLen += a;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
                gCurWheel->flags |= 2;
                if (racer->angVel.x > 0.0f) {
                    racer->angVel.x = 0.0f;
                }
                if (racer->angVel.z < 0.0f) {
                    racer->angVel.z = 0.0f;
                }
                gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
            } else {
                gCurWheel->flags &= ~2;
            }
            gWheelsDown++;
            gRearContacts++;
            gCurWheel->flags |= 0x80000000;
        }

        if (gWheelsDown != 0) {
            gInvContacts = gReciprocals[gWheelsDown];
            gInvFrontContacts = gReciprocals[gFrontWheelsDown];
            gRearWheelsDownRecip = gReciprocals[gRearContacts];
        } else {
            racer->flags |= 0x20000;
            racer->airTime++;
            gInvContacts = gFltMaxPreRace;
            gInvFrontContacts = gFltMaxPreRace;
            gRearWheelsDownRecip = gFltMaxPreRace;
        }

        /* Engine speed. */
        gPreRaceRpmDelta = racer->throttle * 8000.0f;
        if (racer->flags & 0x400) {
            racer->wheelRpm = racer->wheelRpm * 0.5f + gPreRaceRpmDelta * 0.5f;
        } else {
            racer->wheelRpm = racer->wheelRpm * 0.75f + gPreRaceRpmDelta * 0.25f;
        }
        gPreRaceRpmDelta = racer->wheelRpm;
        gPreRaceRpmDelta -= racer->rpm;
        if (gPreRaceRpmDelta > 0.0f) {
            racer->rpm += gPreRaceRpmDelta * 0.125f;
        } else {
            racer->rpm += gPreRaceRpmDelta * 0.0625f;
        }
        if (racer->rpm > 8000.0f) {
            racer->rpm = 8000.0f;
        } else if (racer->rpm < gIdleRpm) {
            racer->rpm = gIdleRpm;
        }

        /* Axle forces. */
        gPhysSin = AngleSinCosLerp(gCurRacerBody->angle[0], &gPhysCos);
        gTotalWheelLoad = -gCurRacerParams->bodyMass * 1.1f;
        a = racer->rpm * 0.2f * 0.000125f;
        gFrontAxleBaseLoad = gTotalWheelLoad * ((-gCurRacerParams->rearAxleZ * gPhysCos - gCurRacerParams->cgHeight * gPhysSin) * gCurRacerParams->invWheelbase - a);
        gRearAxleBaseLoad = gTotalWheelLoad * ((gCurRacerParams->frontAxleZ * gPhysCos + gCurRacerParams->cgHeight * gPhysSin) * gCurRacerParams->invWheelbase + a);
        if (gFrontAxleBaseLoad > 0.0f) {
            gFrontAxleBaseLoad = 0.0f;
        }
        if (gRearAxleBaseLoad > 0.0f) {
            gRearAxleBaseLoad = 0.0f;
        }
        gFrontAxleForce = -gFrontAxleBaseLoad * 0.91f;
        gRearAxleForce = -gRearAxleBaseLoad * 0.91f;
        gPhysSin = AngleSinCosLerp(gCurRacerBody->angle[2], &gPhysCos);
        c = gCurRacerParams->cgHeight;
        c *= gCurRacerParams->frontGrip;
        f = c * gPhysSin;
        d = gPhysCos * 0.5f;
        gWheelLoad0 = gFrontAxleBaseLoad * (d + f);
        gWheelLoad1 = gFrontAxleBaseLoad * (d - f);
        f = gCurRacerParams->cgHeight * gCurRacerParams->rearGrip * gPhysSin;
        gWheelLoad2 = gRearAxleBaseLoad * (d + f);
        gWheel3Load = gRearAxleBaseLoad * (d - f);
        if (gWheelLoad0 > 0.0f) {
            gWheelLoad0 = 0.0f;
        }
        if (gWheelLoad1 > 0.0f) {
            gWheelLoad1 = 0.0f;
        }
        gWheel0GripLoad = -gWheelLoad0 * 0.91f;
        gWheel1GripLoad = -gWheelLoad1 * 0.91f;
        racer->wheelLoad[0] = gWheelLoad0;
        racer->wheelLoad[1] = gWheelLoad1;
        racer->wheelLoad[2] = gWheelLoad2;
        racer->wheelLoad[3] = gWheel3Load;
        if (gWheelLoad2 > 0.0f) {
            gWheelLoad2 = 0.0f;
        }
        if (gWheel3Load > 0.0f) {
            gWheel3Load = 0.0f;
        }
        gWheel2GripLoad = -gWheelLoad2 * 0.91f;
        gWheelForce3 = -gWheel3Load * 0.91f;
        gRacerForce.y = 0.0f;
        gBodyTorque.x = 0.0f;
        gBodyTorque.z = 0.0f;
        gFrontAxleForce = gWheel0GripLoad + gWheel1GripLoad;
        gRearAxleForce = gWheel2GripLoad + gWheelForce3;
        gTotalAxleForce = gFrontAxleForce + gRearAxleForce;
        gFrontAxleBaseLoad = -gFrontAxleForce * 1.1f;
        gRearAxleBaseLoad = -gRearAxleForce * 1.1f;

        /* Front axle. */
        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gFrontWheelsDown != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            gPhysScratch = 0.0f;
            gTotalWheelLoad = 0.0f;
            if (racer->wheel[0].flags & 0x80000000) {
                gRacerGroundNormal.x += racer->wheel[0].normal.x;
                gRacerGroundNormal.y += racer->wheel[0].normal.y;
                gRacerGroundNormal.z += racer->wheel[0].normal.z;
                f = -racer->wheel[0].suspLen * gCurRacerParams->frontSpring;
                gTotalWheelLoad += gWheelLoad0;
                gPhysScratch += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->frontMass * 1.1f;
                    g = (gWheelLoad0 - f) * gCurRacerInvMtx->m[1][1];
                } else {
                    g = gWheelLoad0 * gCurRacerInvMtx->m[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                gBodyTorque.z -= g * gCurRacerParams->frontHalfTrack;
            } else {
                a = gWheelLoad0 - gCurRacerParams->frontMass * 1.1f;
                gRacerForce.y += a;
                g = a * gCurRacerInvMtx->m[1][1];
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                gBodyTorque.z -= g * 0.5f * gCurRacerParams->frontHalfTrack;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                f = -gCurWheelPair->suspLen * gCurRacerParams->frontSpring;
                gTotalWheelLoad += gWheelLoad1;
                gPhysScratch += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->frontMass * 1.1f;
                    g = (gWheelLoad1 - f) * gCurRacerInvMtx->m[1][1];
                } else {
                    g = gWheelLoad1 * gCurRacerInvMtx->m[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                gBodyTorque.z += g * gCurRacerParams->frontHalfTrack;
            } else {
                a = gWheelLoad1 - gCurRacerParams->frontMass * 1.1f;
                gRacerForce.y += a;
                g = a * gCurRacerInvMtx->m[1][1];
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
                gBodyTorque.z += g * 0.5f * gCurRacerParams->frontHalfTrack;
            }
            gRacerGroundNormal.x *= gInvFrontContacts;
            gRacerGroundNormal.y *= gInvFrontContacts;
            gRacerGroundNormal.z *= gInvFrontContacts;
            if (gPhysScratch < 0.0f) {
                gRacerForce.y -= 2.0f * gCurRacerParams->frontMass * 1.1f;
            } else {
                gRacerForce.y += gPhysScratch * gCurRacerMtx->m[1][1];
            }
            g = -gFrontAxleBaseLoad + 2.0f * gCurRacerParams->frontMass * 1.1f;
            gPhysScratch = g;
            gRacerForce.y += gTotalWheelLoad * gRacerGroundNormal.y;
        } else {
            gPhysScratch = 2.0f * gCurRacerParams->frontMass * 1.1f;
            b = gFrontAxleBaseLoad - gPhysScratch;
            gRacerForce.y += b;
            if (gWheelsDown != 0) {
                g = b * gCurRacerInvMtx->m[1][1];
                gBodyTorque.x += g * gCurRacerParams->wheelbase;
            } else {
                g = -gPhysScratch * gCurRacerInvMtx->m[1][1];
                gBodyTorque.x += g * gCurRacerParams->frontAxleZ;
            }
        }

        /* Rear axle. */
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gRearContacts != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            gPhysScratch = 0.0f;
            gTotalWheelLoad = 0.0f;
            if (racer->wheel[2].flags & 0x80000000) {
                gRacerGroundNormal.x += racer->wheel[2].normal.x;
                gRacerGroundNormal.y += racer->wheel[2].normal.y;
                gRacerGroundNormal.z += racer->wheel[2].normal.z;
                f = -racer->wheel[2].suspLen * gCurRacerParams->rearSpring;
                gTotalWheelLoad += gWheelLoad2;
                gPhysScratch += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->rearMass * 1.1f;
                    g = (gWheelLoad2 - f) * gCurRacerInvMtx->m[1][1];
                } else {
                    g = gWheelLoad2 * gCurRacerInvMtx->m[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
                gBodyTorque.z -= g * 0.5f * gCurRacerParams->rearHalfTrack;
            } else {
                a = gWheelLoad2 - gCurRacerParams->rearMass * 1.1f;
                gRacerForce.y += a;
                g = a * gCurRacerInvMtx->m[1][1];
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
                gBodyTorque.z -= g * gCurRacerParams->rearHalfTrack;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                f = -gCurWheelPair->suspLen * gCurRacerParams->rearSpring;
                gTotalWheelLoad += gWheel3Load;
                gPhysScratch += f;
                if (f < 0.0f) {
                    f = gCurRacerParams->rearMass * 1.1f;
                    g = (gWheel3Load - f) * gCurRacerInvMtx->m[1][1];
                } else {
                    g = gWheel3Load * gCurRacerInvMtx->m[1][1] + f;
                }
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
                gBodyTorque.z += g * 0.5f * gCurRacerParams->rearHalfTrack;
            } else {
                a = gWheel3Load - gCurRacerParams->rearMass * 1.1f;
                gRacerForce.y += a;
                g = a * gCurRacerInvMtx->m[1][1];
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
                gBodyTorque.z += g * gCurRacerParams->rearHalfTrack;
            }
            gRacerGroundNormal.x *= gRearWheelsDownRecip;
            gRacerGroundNormal.y *= gRearWheelsDownRecip;
            gRacerGroundNormal.z *= gRearWheelsDownRecip;
            if (gPhysScratch < 0.0f) {
                gRacerForce.y -= 2.0f * gCurRacerParams->rearMass * 1.1f;
            } else {
                gRacerForce.y += gPhysScratch * gCurRacerMtx->m[1][1];
            }
            g = -gRearAxleBaseLoad + 2.0f * gCurRacerParams->rearMass * 1.1f;
            gPhysScratch = g;
            gRacerForce.y += gTotalWheelLoad * gRacerGroundNormal.y;
        } else {
            gPhysScratch = 2.0f * gCurRacerParams->rearMass * 1.1f;
            b = gRearAxleBaseLoad - gPhysScratch;
            gRacerForce.y += b;
            if (gWheelsDown != 0) {
                g = b * gCurRacerInvMtx->m[1][1];
                gBodyTorque.x -= g * gCurRacerParams->wheelbase;
            } else {
                g = -gPhysScratch * gCurRacerInvMtx->m[1][1];
                gBodyTorque.x += g * gCurRacerParams->rearAxleZ;
            }
        }

        /* Integrate the vertical and angular accelerations. */
        racer->accel.y = gRacerForce.y * FloatRecipSafe(gTotalAxleForce);
        racer->vel.y += gPhysicsStep * racer->accel.y;
        racer->angAccel.x = gBodyTorque.x * gCurRacerParams->invInertiaX;
        racer->angAccel.z = gBodyTorque.z * gCurRacerParams->invInertiaZ;
        racer->angVel.x += gPhysicsStep * racer->angAccel.x;
        racer->angVel.z += gPhysicsStep * racer->angAccel.z;

        /* Ground friction. */
        if (gWheelsDown != 0) {
            if ((racer->wheel[0].flags & 0x80000000 || racer->wheel[1].flags & 0x80000000)
                && (racer->wheel[2].flags & 0x80000000 || racer->wheel[3].flags & 0x80000000)) {
                gLocalVel.x = racer->vel.x * gCurRacerInvMtx->m[0][0] + racer->vel.y * gCurRacerInvMtx->m[0][1] + racer->vel.z * gCurRacerInvMtx->m[0][2];
                gLocalVel.y = racer->vel.x * gCurRacerInvMtx->m[1][0] + racer->vel.y * gCurRacerInvMtx->m[1][1] + racer->vel.z * gCurRacerInvMtx->m[1][2];
                gLocalVel.z = racer->vel.x * gCurRacerInvMtx->m[2][0] + racer->vel.y * gCurRacerInvMtx->m[2][1] + racer->vel.z * gCurRacerInvMtx->m[2][2];
                if (gLocalVel.y < 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                    } else {
                        a = gCurRacerParams->frontBump;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
                    } else {
                        a *= gCurRacerParams->rearBump;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontRebound;
                    } else {
                        a = gCurRacerParams->frontRebound;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearRebound;
                    } else {
                        a *= gCurRacerParams->rearRebound;
                    }
                }
                gLocalVel.y *= a;
                racer->vel.y = gLocalVel.x * gCurRacerMtx->m[1][0] + gLocalVel.y * gCurRacerMtx->m[1][1] + gLocalVel.z * gCurRacerMtx->m[1][2];
                if (racer->angVel.x > 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontRebound;
                    } else {
                        a = gCurRacerParams->frontRebound;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
                    } else {
                        a *= gCurRacerParams->rearBump;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                    } else {
                        a = gCurRacerParams->frontBump;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearRebound;
                    } else {
                        a *= gCurRacerParams->rearRebound;
                    }
                }
                racer->angVel.x *= a;
                if (racer->angVel.z > 0.0f) {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontBump;
                    } else if (racer->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->frontBump;
                    } else {
                        a = gCurRacerParams->frontRebound;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearBump;
                    } else if (racer->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->rearBump;
                    } else {
                        a *= gCurRacerParams->rearRebound;
                    }
                } else {
                    if (gFrontWheelsDown == 2) {
                        a = gCurRacerParams->frontRebound * gCurRacerParams->frontBump;
                    } else if (racer->wheel[0].flags & 0x80000000) {
                        a = gCurRacerParams->frontRebound;
                    } else {
                        a = gCurRacerParams->frontBump;
                    }
                    if (gRearContacts == 2) {
                        a *= gCurRacerParams->rearRebound * gCurRacerParams->rearBump;
                    } else if (racer->wheel[0].flags & 0x80000000) {
                        a *= gCurRacerParams->rearRebound;
                    } else {
                        a *= gCurRacerParams->rearBump;
                    }
                }
                racer->angVel.z *= a;
            } else {
                if (racer->wheel[0].flags & 0x80000000) {
                    if (racer->angVel.x < 0.0f) {
                        racer->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (racer->angVel.z > 0.0f) {
                        racer->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
                if (racer->wheel[1].flags & 0x80000000) {
                    if (racer->angVel.x < 0.0f) {
                        racer->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (racer->angVel.z < 0.0f) {
                        racer->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
                if (racer->wheel[2].flags & 0x80000000) {
                    if (racer->angVel.x > 0.0f) {
                        racer->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (racer->angVel.z > 0.0f) {
                        racer->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
                if (racer->wheel[3].flags & 0x80000000) {
                    if (racer->angVel.x > 0.0f) {
                        racer->angVel.x *= gCurRacerParams->frontBump;
                    }
                    if (racer->angVel.z < 0.0f) {
                        racer->angVel.z *= gCurRacerParams->frontBump;
                    }
                }
            }
        }

        /* Suspension travel. */
        a = racer->angVel.x;
        f = racer->angVel.z;
        g = racer->vel.x * gCurRacerInvMtx->m[1][0] + racer->vel.y * gCurRacerInvMtx->m[1][1] + racer->vel.z * gCurRacerInvMtx->m[1][2];

        gCurWheel = &racer->wheel[0];
        gPhysScratch = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (gPhysScratch - gCurWheel->compression);
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[1];
        gPhysScratch = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (gPhysScratch - gCurWheel->compression);
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[2];
        gPhysScratch = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (gPhysScratch - gCurWheel->compression);
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[3];
        gPhysScratch = a * gCurRacerBody->frontZ - f * gCurWheel->localX + g;
        gCurWheel->suspLen += gPhysicsStep * (gPhysScratch - gCurWheel->compression);
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

        /* Orientation. */
        racer->angle[0] += gPhysicsStep * racer->angVel.x * 2.1474836e9f * 0.31830987f;
        racer->angle[2] += gPhysicsStep * racer->angVel.z * 2.1474836e9f * 0.31830987f;
        gCurRacerBody->angle[0] = MathAngleFromFloat(&racer->angle[0]);
        gCurRacerBody->angle[1] = MathAngleFromFloat(&racer->angle[1]);
        gCurRacerBody->angle[2] = MathAngleFromFloat(&racer->angle[2]);
        racer->pos.y += racer->vel.y;
        MtxEulerTransAndInv(gCurRacerBody->angle, &racer->pos.x, gCurRacerMtx, gCurRacerInvMtx);
        gRacerMtxPtrs[racer->index] = gCurRacerMtx;
        gRacerInvMtxPtrs[racer->index] = gCurRacerInvMtx;

        /* Wheel positions in world space. */
        e = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + racer->pos.x;
        racer->wheel[0].worldPos.x = gCurRacerMtx->m[0][0] * racer->wheel[0].localX + gCurRacerMtx->m[0][1] * (racer->wheel[0].localY - gCurRacerBody->frontY) + e;
        racer->wheel[1].worldPos.x = gCurRacerMtx->m[0][0] * racer->wheel[1].localX + gCurRacerMtx->m[0][1] * (racer->wheel[1].localY - gCurRacerBody->frontY) + e;
        e = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + racer->pos.y;
        racer->wheel[0].worldPos.y = gCurRacerMtx->m[1][0] * racer->wheel[0].localX + gCurRacerMtx->m[1][1] * (racer->wheel[0].localY - gCurRacerBody->frontY) + e;
        racer->wheel[1].worldPos.y = gCurRacerMtx->m[1][0] * racer->wheel[1].localX + gCurRacerMtx->m[1][1] * (racer->wheel[1].localY - gCurRacerBody->frontY) + e;
        e = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + racer->pos.z;
        racer->wheel[0].worldPos.z = gCurRacerMtx->m[2][0] * racer->wheel[0].localX + gCurRacerMtx->m[2][1] * (racer->wheel[0].localY - gCurRacerBody->frontY) + e;
        racer->wheel[1].worldPos.z = gCurRacerMtx->m[2][0] * racer->wheel[1].localX + gCurRacerMtx->m[2][1] * (racer->wheel[1].localY - gCurRacerBody->frontY) + e;
        e = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + racer->pos.x;
        racer->wheel[2].worldPos.x = gCurRacerMtx->m[0][0] * racer->wheel[2].localX + gCurRacerMtx->m[0][1] * (racer->wheel[2].localY - gCurRacerBody->rearY) + e;
        racer->wheel[3].worldPos.x = gCurRacerMtx->m[0][0] * racer->wheel[3].localX + gCurRacerMtx->m[0][1] * (racer->wheel[3].localY - gCurRacerBody->rearY) + e;
        e = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + racer->pos.y;
        racer->wheel[2].worldPos.y = gCurRacerMtx->m[1][0] * racer->wheel[2].localX + gCurRacerMtx->m[1][1] * (racer->wheel[2].localY - gCurRacerBody->rearY) + e;
        racer->wheel[3].worldPos.y = gCurRacerMtx->m[1][0] * racer->wheel[3].localX + gCurRacerMtx->m[1][1] * (racer->wheel[3].localY - gCurRacerBody->rearY) + e;
        e = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + racer->pos.z;
        racer->wheel[2].worldPos.z = gCurRacerMtx->m[2][0] * racer->wheel[2].localX + gCurRacerMtx->m[2][1] * (racer->wheel[2].localY - gCurRacerBody->rearY) + e;
        racer->wheel[3].worldPos.z = gCurRacerMtx->m[2][0] * racer->wheel[3].localX + gCurRacerMtx->m[2][1] * (racer->wheel[3].localY - gCurRacerBody->rearY) + e;

        if (i == gPhysicsSubsteps) {
            WheelFindGround(&racer->wheel[0]);
        } else {
            WheelReprojectPlane((s32 *)racer->wheel); /* walks the four records as words */
        }
    }
    RacerSyncBody(racer, gCurRacerBody);
}

/* Parked draft (2026-10-22, pass 30): first semantic draft of the player
 * racer physics step (35,980 bytes, 8,994 lines). kscore 3,120 raw, 765 with
 * registers masked; compiles to 35,592 bytes (retail 35,980).
 * Built from m2c (jump table D_80087510 supplied as jtbl rodata) and the
 * sibling drafts 8001ADA4/8002601C (same Racer/Wheel/Params/Body types).
 * Known:
 * - Per-section float temporaries (a4, b4, ... one set per commented
 *   section): one set of function-wide floats crossed calls everywhere,
 *   took f20-f30 and pushed the hoisted 0.0f into a GPR (masked 1,226 ->
 *   753); retail keeps 0.0f in f30, 1.0f/0.5f in s3/s4 and spills boost
 *   (sp+20) and the sub-step count (sp+28, reused for the skid flags).
 * - The contact switch bodies are in source order general (6,7,9,11,13,14,
 *   15), 3, 12, 5, 10, 1, 2, 4, 8 (from the jump table); its `g` keeps the
 *   last wheel's ground height when no case runs (tested afterwards).
 * - Grip blocks test `e + f < h` first (no-slide path laid out first); the
 *   rear slide flags are 4 / (e*1.5<=f ? 0x18|8) / 4 + (0x18|8).
 * - Each wheel's surface index is read into a local (n) at the top of its
 *   contact block: retail computes surface * 12 once and reloads
 *   gCurRacerParams->tyreAdjust per table term (3,300 -> 3,120 raw).
 * - The landing block tests airTime >= 11 first; the sound defaults to 0x3CF
 *   before `if (n < 2)`; gSurfaceLooseFlags is s8 (lb).
 * - Engine torque: the table interpolation times the gear ratio is computed
 *   before gDriveTorque = 0 and the 0x400 tests, then e *= 100/10 in place.
 * - RacerStartSpinOut(racer, 1) and RacerWrapAngles(racer) take the racer only (m2c's
 *   float arguments were leftover f12 values); func_8005D190 is the sqrtf
 *   fallback of the inline sqrt.s.
 * Left: scheduling/allocation throughout (load order in the weight-transfer
 *   and four-wheel load blocks, the 0.1815/-0.2541 steering clamp that
 *   retail cross-jumps after loading the limit into one register, the
 *   (s32)(float)body->chassisAngle[2] argument), the frame (retail 224 bytes,
 *   saving s0-s8 with &gAxleForce hoisted into s8; here 208), and the per-section variable split
 *   is approximate.
 * 2026-10-22 (pass 33): 1,792/261 -> 654 raw / 140 masked.
 * - k and n are one int local except where both are live (surface index,
 *   loop counter, switch flags); racer now gets s1 as in retail.
 * - Loop head: `t = racer->steer * 0.8f * steerRange` after the angle copy, stored to
 *   steerAngle after the table lookups (as 8002601C); brake cube as
 *   `b = x * x; b *= x;`.
 * - Gear interpolation: a short temp for c * 0.002f; the rpm delta reuses b;
 *   gDriveTorque = 0 before d; `d = interp; d *= ratio;`; else arm computes the
 *   interpolation into i before clearing flag 0x400; gear factor in b.
 * - gPathBoostVel/80/84 are one RacerVec3 (in-struct: the vel -= stores now block
 *   the next load as in retail).
 * - Suspension: wheel[0] flags &= ~2 after the h2 dot product.
 * - gAxleForce x/z update order picks retail's s8 vs absolute addressing
 *   (x first -> the s8 base; z first -> absolute); front/rear 903FC.x/.z
 *   statement orders.
 * - Float temporaries re-split by a web-renaming climb (p33/a/webs.py: each
 *   def-to-def web renamed to a dead local; host gcc -O2 output identical).
 * Left: float register choices (retail f20 vs f8 in several blocks), the
 *   front axle block's schedule (w loads before the 903FC.x store), and
 *   in-place `w *= 0.67f/0.8f; w *= w;` grip form (retail; masked-neutral
 *   here).
 * 2026-10-22 (pass 34): masked 140 -> 32 (raw 654 -> 817; register-only lines
 * rose because allocation shifted). Structural fixes: wheel positions written
 * out with an outer local (as in 8001ADA4) instead of an inline helper;
 * gSurfaceGripTyreAdj/gSurfaceLooseFlags are const tables; 903FC.z sum computed into a temp
 * before the 881A4 updates, which use gLateralAccel*gTotalAxleForce*0.5f inline;
 * b2/d2/c2 row order; `gFrontWheelLoad0 = gFrontWheelLoad1 = ...` chain order (stops a
 * cross-jump); grip z scaled in place; boost multiplier per arm; swapped
 * gLateralAccel compare; table-index sum through a float local; row0 into j
 * first; ternary clamp test; i2 split product; angle[1] before [2]; scale
 * factor through a local; p/b webs renamed. Verified with a host
 * differential harness (p34/a/semtest.py, 1000 seeds) against the pass-32
 * draft: identical state and call logs. Next: a semtest-gated renaming
 * climb to recover the raw score.
 * 2026-10-23 (pass 35): 817/32 -> 124/3 masked. Semantics-gated renaming
 * climb (p35/d/webs5.py; each accepted rename checked by semtest.py on 300
 * seeds): float and int webs plus fresh locals. Real fix: ParticleSpawnSurface takes
 * two arguments (model, slot; see its matched source), so the calls drop the
 * fake third argument and the wheel flag is a plain temp. Shapes: in-place
 * `q *= -0.91f; gUphillFactor = q;`, surface indices through n, stepwise
 * surface==9 count, `count = racer->flags & 0x30` before the wheel flags,
 * `j += gLongAccelBias` split, `wheel->suspLen > params->frontSuspMax/rearSuspMax` operand order, the
 * spin-angle wrap/abs written into j, spin product through j, m2 * gTotalAxleForce
 * into its own local (sc), axle 2.2f products in short locals with the
 * negation in q, vec scaling grouped before the 903FC.y update, p's clamp web
 * in c, grip squared through j, and `u *= c;` on the limit's line (retail has
 * no line break there). Left: global-alloc swaps among long-lived float
 * locals (d2, j, the -gFrontAxleBaseLoad CSE value, a2), the RacerMoveCollide/E04 result
 * copy (a1/a0 instead of v0), a jump-table kscore artifact.
 * Pass 36 (2026-10-24): 124 -> 71 raw, masked 3 -> 1 (the 1 is the switch
 * jump-table %lo that kscore cannot resolve). Retail-derived shapes: the
 * RacerMoveCollide/80010E04 result goes through its own int `res` (v0, no s0
 * copy); the spin-angle wrap is `b = b < 0 ? b + 360 : 360 - b` (all arms
 * into a temp); `i2 *= i2 * i2; i2 = 1 - i2;` in place; grip squared into
 * j; `if (gDriveTorque >= gRearBrakeTorque)` load order; the gear factor starts
 * `d = 572.95776f; d *= ratio * rpm` (reload puts the constant in d's reg);
 * the third rotated row goes through w before AngleAtan2Lerp. The rest are
 * register choices among long-lived float locals in the front/rear axle and
 * grip blocks, the g2 limit temp, the 2198 product and the tail forwardSpeed
 * clamp; a semtest-gated rename/swap annealer and an exhaustive single-web
 * climb are both at a local optimum here.
 */
/* 2026-10-22 (pass 32): 3,120 -> 1,792 raw (765 -> 261 masked).
 * - Float locals merged into a small reused set (slot-assignment climb over
 *   the per-section temporaries; the original evidently reused a few floats
 *   like 8001ADA4, which keeps retail's f20-f28 roles).
 * - Fixes: surface test is (w0>=3 && w1>=3 && grip<0.95)||(... && grip<0.65)
 *   (draft had w1<3); b *= 0.25f before the angvel[0] branches (one call
 *   after cross-jumping); -vel*k product held in a local before the
 *   RandSigned call; gWheelsDown != 0 arm first with `a = -a` in the else;
 *   spinAngle += x < 0 ? -x : x; count |= ... as separate statements; flag
 *   shift through k; wheel pointers set front then rear around the normal
 *   sums (retail keeps both stores); grip blend duplicated into both arms;
 *   forwardSpeed held in a local; gTotalWheelLoad = -gRearAxleBaseLoad/-gFrontAxleBaseLoad written next
 *   to its += ; rear-axle [2] term computed early into the reused variable.
 * - Left: racer/k swap (retail k=s0, racer=s1; racer's global-alloc priority wins here),
 *   so most raw lines differ only in s0/s1; gAxleForce base-register vs
 *   absolute accesses in a few blocks; sched order in the axle-load blocks. */
/* 2026-10-25 (pass 37): 71 raw -> exact (exact.py: only the jump-table
 * %hi/%lo words, which the build relocates via the kmc-rodata marker).
 * - GCC 2.7 gives each variable one pseudo, so retail's register per web
 *   says which webs share a variable. Every callee-saved float web was
 *   regrouped onto the variable of its retail register (w=f20, b=f22,
 *   c=f24, rx=f26, q=f28; each rename semtest-gated), with j kept separate
 *   (j and b are both f22 but j's rows overlap b's def). Many per-section
 *   names became unused and were dropped.
 * - Front block: the steer-dot j is q; b = racer->forwardSpeed for gLocalVel is w;
 *   the rotated row/z (h2/rz) are w in place (`w = j*m20 + w*m22`,
 *   `w = b*s + w*c`). Rear grip block: the limit is b and its square c
 *   (front/rear now alike). The cube factor uses c; the 2056 clamp limit
 *   is a separate local (retail temp f2).
 * - `gEngineTorque = 0.0f;` sits with the gAxleForce zeroing (store order).
 * - gRearAxleForce is computed before gFrontAxleForce (exact.py; kscore masks it).
 * - Zero-init pairs (`b = 0; c = 0;` before the loose-ground loop, `j = 0;
 *   c = 0;` before the contact switch): CSE makes the longer-lived register
 *   canonical and swaps the copy, so retail's b-const/c-copy and
 *   j-const/c-copy need b and j to outlive c. Hence the loose-ground
 *   counters are j (not b) and the per-wheel spin value at the end is j;
 *   c's last use is the wheel[2] product. */

/* Player racer physics: gPhysicsSubsteps sub-steps of engine, steering, axle
   loads, tyre friction, suspension, integration and ground contact. */
void RacerPhysicsDrive(Racer *racer)
{
    s32 fr7;
    s32 fr6;
    float fr5;
    float fr4;
    float fr3;
    float fr2;
    float tq;
    float fr1;
    float fr0;
    float boost;
    s32 count;
    s32 k;
    s32 k2;
    s32 n;
    float b;
    float c;
    float rx;
    float j;
    float o;
    float spd;
    float q;
    float w;
    float rev;
    float e2;
    float lat;
    float g2;
    float slip;
    float i2;
    float ax2;
    float o2;
    float bscale;
    float sc;
    s32 res;
    float a3;
    float dz3;

    boost = racer->boost;
    if (racer->shiftBoostTimer > 0) {
        boost += racer->shiftBoostTimer * 0.02f;
        racer->shiftBoostTimer--;
    }
    gCurRacerParams = racer->params;
    gCurRacerBody = racer->body;
    gCurRacerMtx = &gRacerMatrices[racer->index];
    gCurRacerInvMtx = &gRacerInvMtx[racer->index];
    if (racer->flags & 0x10000000) {
        RacerStartNitro(racer);
    }
    for (count = gPhysicsSubsteps; count > 0; count--) {
        gYawDelta = racer->angle[1];
        tq = racer->steer * 0.8f * gCurRacerParams->steerRange;
        gPrevFrontContacts = gBitCount2[racer->prevGroundedWheels & 3];
        gRearWheelsDownPrev = gBitCount2[(racer->prevGroundedWheels >> 2) & 3];
        gPrevContacts = gPrevFrontContacts + gRearWheelsDownPrev;
        gFrontWheelsDown = gBitCount2[racer->groundedWheels & 3];
        gRearContacts = gBitCount2[(racer->groundedWheels >> 2) & 3];
        racer->steerAngle = tq;
        gWheelsDown = gFrontWheelsDown + gRearContacts;
        if (gWheelsDown != 0) {
            gInvContacts = gReciprocals[gWheelsDown];
            gInvFrontContacts = gReciprocals[gFrontWheelsDown];
            gRearWheelsDownRecip = gReciprocals[gRearContacts];
        } else {
            gInvContacts = gFltMaxDrive;
            gInvFrontContacts = gFltMaxDrive;
            gRearWheelsDownRecip = gFltMaxDrive;
        }
        if (racer->brake >= 0.05f) {
            b = racer->brake * racer->brake;
            b *= racer->brake;
            gFrontBrakeTorque = b * 5500.0f;
            gRearBrakeTorque = gFrontBrakeTorque;
        } else {
            gFrontBrakeTorque = 0.0f;
            gRearBrakeTorque = 0.0f;
        }
        gCurWheel = &racer->wheel[2];
        if (racer->gear > 0) {
            gRpmWork = racer->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gRpmWork *= gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio;
            if (gRpmWork < 0.0f) {
                gRpmWork = -gRpmWork;
            }
        } else if (racer->gear == -1) {
            gRpmWork = racer->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gRpmWork *= gCurRacerParams->gearRatio[0] * -1.5f * racer->driveRatio;
            if (gRpmWork < 0.0f) {
                gRpmWork = -gRpmWork;
            }
        } else {
            gRpmWork = racer->throttle * 8000.0f;
        }
        b = racer->throttle * 8000.0f;
        racer->wheelRpm = racer->wheelRpm * 0.75f + gRpmWork * 0.25f;
        gRpmWork = racer->wheelRpm;
        c = b - gRpmWork;
        if (racer->gear == 1) {
            if ((gRpmWork < 2500.0f) & (c > 0.0f)) {
                if (c < 2000.0f) {
                    c = b;
                } else {
                    c = gRpmWork + 2000.0f;
                }
            } else if ((gRpmWork < 4500.0f) & (c > 0.0f)) {
                if (gRpmWork + c < 4500.0f) {
                    c = b;
                } else {
                    c = 4500.0f;
                }
            } else {
                c = gRpmWork;
            }
            if (c > 8000.0f) {
                c = 8000.0f;
            }
        } else {
            c = gRpmWork;
            if (c < 750.0f) {
                c = 750.0f;
            }
        }
        if (c > 8000.0f) {
            c = 8000.0f;
        }
        rev = c * 0.002f;
        k = rev;
        c = rev - k;
        if (racer->gear > 0) {
            if ((racer->groundedWheels & 0xC) && (b = gRpmWork - b) > 0.0f) {
                gDriveTorque = 0.0f;
                c = gRpmBrakeCurve[k] * (1.0f - c) + gRpmBrakeCurve[k + 1] * c;
                c *= gCurRacerParams->gearRatio[racer->gear - 1];
                if (gRpmBrakeCurve[k + 1] == 0.0f) {
                    racer->flags &= ~0x400;
                }
                if (racer->flags & 0x400) {
                    c *= 100.0f;
                } else {
                    c *= 10.0f;
                }
                if (b < 1000.0f) {
                    b *= 0.001f;
                    racer->flags &= ~0x400;
                    c *= b;
                }
                gRearBrakeTorque += c;
            } else {
                tq = gEngineTorqueCurve[k] * (1.0f - c) + gEngineTorqueCurve[k + 1] * c;
                racer->flags &= ~0x400;
                gEngineTorque = gCurRacerParams->engineTorque * tq;
                if (racer->throttle < 0.05f) {
                    gEngineTorque *= 0.0f;
                }
                b = gGearTorqueScale[racer->gear] * gCurRacerParams->gearRatio[racer->gear - 1];
                gDriveTorque = racer->torqueScale * gEngineTorque * b;
                if (racer->flags & 0x400000) {
                    gDriveTorque *= 1.33f;
                }
                if (racer->flags & 0x2000) {
                    gRpmWork = 750.0f;
                    racer->rpm -= 1000.0f;
                }
                if (racer->shiftBoostTimer != 0) {
                    racer->rpm += racer->shiftBoostTimer * 30;
                }
            }
        } else if (racer->gear == -1) {
            gEngineTorque = gCurRacerParams->engineTorque * (gEngineTorqueCurve[k] * (1.0f - c) + gEngineTorqueCurve[k + 1] * c);
            if (racer->throttle < 0.05f) {
                gEngineTorque = 0.0f;
            }
            gDriveTorque = racer->torqueScale * -1.5f * gCurRacerParams->gearRatio[0] * gEngineTorque;
        } else {
            gDriveTorque = 0.0f;
        }
        if (gCurWheel->flags & 0x10) {
            if (gRearContacts != 0) {
                gRpmWork = 100.0f;
            } else {
                gRpmWork = 200.0f;
            }
        } else if ((gCurWheel->flags & 0x20) && (gCurWheel->spin == 0.0f || gRearContacts == 0)) {
            if (gRearContacts != 0) {
                gRpmWork = -100.0f;
            } else {
                gRpmWork = -200.0f;
            }
        } else {
            if (gRpmWork < 750.0f) {
                gRpmWork = racer->throttle * 8000.0f;
            }
            gRpmWork = (gRpmWork - racer->rpm) * 0.125f;
        }
        racer->rpm += gRpmWork;
        if (racer->rpm > 8000.0f) {
            racer->rpm = 8000.0f;
        } else if (racer->rpm < gIdleRpm) {
            racer->rpm = gIdleRpm;
        }
        if (racer->flags & 0x10) {
            gDriveTorque = 0.0f;
        }
        gFwdDragForce = racer->forwardSpeed * 0.00175f * racer->forwardSpeed;
        if (racer->forwardSpeed < 0.0f) {
            gFwdDragForce = -gFwdDragForce;
        }
        if (racer->groundedWheels == 0) {
            gFwdDragForce *= 0.5f;
        }
        gFwdDragForce *= gCurRacerParams->dragScale;
        gSideDragForce = racer->sideSpeed * 0.00175f * racer->sideSpeed;
        if (racer->sideSpeed < 0.0f) {
            gSideDragForce = -gSideDragForce;
        }
        gSteerRadians = racer->steerAngle * 1.4629181e-9f;
        if (gFrontWheelsDown != 0 && gRearContacts != 0 && gSteerRadians != 0.0f) {
            gTurnCurvature = -gCurRacerParams->invWheelbase * gSteerRadians;
            gTurnRadius = FloatRecipSafe(gTurnCurvature);
            b = racer->forwardSpeed;
            if (b < 0.0f) {
                b = -b;
            }
            if (b > 273.77777f) {
                b = 273.77777f;
            }
            gLateralAccel = b * b * gTurnCurvature;
        } else {
            gTurnCurvature = 0.0f;
            gLateralAccel = 0.0f;
            gTurnRadius = gFltMaxDrive;
        }
        if (gLateralAccel > racer->latAccel) {
            racer->latAccel = racer->latAccel * 0.9f + gLateralAccel * 0.1f;
        } else {
            racer->latAccel = racer->latAccel * 0.4f + gLateralAccel * 0.6f;
        }

        /* Steering load split. */
        if (__builtin_abs(gCurRacerBody->angle[0]) <= 0x3FFFFFFF) {
            j = gCurRacerBody->chassisAngle[0] * 0.75f;
            gPhysSin = AngleSinCosLerp(j, &gPhysCos);
            gTotalWheelLoad = -gCurRacerParams->bodyMass * 1.1f;
            j = racer->longAccel;
            if (j > 0.55f) {
                j = 0.55f;
            } else if (j < -0.77f) {
                j = -0.77f;
            }
            c = racer->speed * 0.0036525426f;
            if (c > 1.0f) {
                c = 1.0f;
            }
            c = (racer->gripScale - 0.9f) * (c * 0.8f + 0.2f) + 1.0f;
            if (j > 0.18150002f) {
                j = c * (j - 0.18150002f) + 0.18150002f;
            } else if (j < -0.2541f) {
                j = c * (j - -0.2541f) + -0.2541f;
            }
            b = j * (-gCurRacerParams->bodyMass * 3.0f * gCurRacerParams->cgHeight * gPhysCos);
            gFrontAxleLoad = (gTotalWheelLoad * (-gCurRacerParams->rearAxleZ * gPhysCos - gCurRacerParams->cgHeight * gPhysSin) - b) * gCurRacerParams->invWheelbase;
            gRearAxleLoad = (gTotalWheelLoad * (gCurRacerParams->frontAxleZ * gPhysCos + gCurRacerParams->cgHeight * gPhysSin) + b) * gCurRacerParams->invWheelbase;
        } else {
            gFrontAxleLoad = gRearAxleLoad = -gCurRacerParams->bodyMass * 1.1f * 0.5f;
        }
        if (__builtin_abs(gCurRacerBody->angle[2]) <= 0x3FFFFFFF) {
            gRearAxleForce = -gRearAxleLoad * 0.91f;
            gFrontAxleForce = -gFrontAxleLoad * 0.91f;
            j = gCurRacerBody->chassisAngle[2];
            gPhysSin = AngleSinCosLerp(j, &gPhysCos);
            o = gPhysCos * 0.5f;
            c = gCurRacerParams->cgHeight * gCurRacerParams->frontGrip * gPhysSin;
            b = racer->latAccel * racer->gripScale * gCurRacerParams->cgHeight * gPhysCos * gFrontAxleForce * gCurRacerParams->frontGrip;
            gFrontWheelLoad0 = gFrontAxleLoad * (o + c) - b;
            gFrontWheelLoad1 = gFrontAxleLoad * (o - c) + b;
            c = gCurRacerParams->cgHeight * gCurRacerParams->rearGrip * gPhysSin;
            b = racer->latAccel * racer->gripScale * gCurRacerParams->cgHeight * gPhysCos * gRearAxleForce * gCurRacerParams->rearGrip;
            gRearWheelLoad0 = gRearAxleLoad * (o + c) - b;
            gRearWheelLoad1 = gRearAxleLoad * (o - c) + b;
        } else {
            gFrontWheelLoad0 = gFrontWheelLoad1 = gFrontAxleBaseLoad * 0.5f;
            gRearWheelLoad0 = gRearWheelLoad1 = gRearAxleBaseLoad * 0.5f;
        }

        /* Mean ground normal under the four wheels. */
        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        gAvgWheelNormal.x = gCurWheel->normal.x + gCurWheelPair->normal.x;
        gAvgWheelNormal.y = gCurWheel->normal.y + gCurWheelPair->normal.y;
        gAvgWheelNormal.z = gCurWheel->normal.z + gCurWheelPair->normal.z;
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        gAvgWheelNormal.x += gCurWheel->normal.x + gCurWheelPair->normal.x;
        gAvgWheelNormal.y += gCurWheel->normal.y + gCurWheelPair->normal.y;
        gAvgWheelNormal.z += gCurWheel->normal.z + gCurWheelPair->normal.z;
        gAvgWheelNormal.x *= 0.25f;
        gAvgWheelNormal.y *= 0.25f;
        gAvgWheelNormal.z *= 0.25f;
        gPhysSin = AngleSinCosLerp(gCurRacerBody->angle[1], &gPhysCos);
        gCorneringForce.x = gLateralAccel * 0.599991f * gPhysCos;
        gCorneringForce.y = 0.0f;
        gCorneringForce.z = gLateralAccel * -0.599991f * gPhysSin;
        q = gCorneringForce.x * gAvgWheelNormal.x + gAvgWheelNormal.y * gCorneringForce.y + gCorneringForce.z * gAvgWheelNormal.z;
        if (q < 0.0f) {
            q *= -0.91f;
            gUphillFactor = q;
            gFrontWheelLoad0 += q * gFrontWheelLoad0;
            gFrontWheelLoad1 += q * gFrontWheelLoad1;
            gRearWheelLoad0 += q * gRearWheelLoad0;
            gRearWheelLoad1 += q * gRearWheelLoad1;
        } else {
            gUphillFactor = 0.0f;
        }
        if (gFrontWheelLoad0 > 0.0f) {
            gFrontWheelLoad0 = 0.0f;
        }
        if (gFrontWheelLoad1 > 0.0f) {
            gFrontWheelLoad1 = 0.0f;
        }
        if (gRearWheelLoad0 > 0.0f) {
            gRearWheelLoad0 = 0.0f;
        }
        if (gRearWheelLoad1 > 0.0f) {
            gRearWheelLoad1 = 0.0f;
        }
        gTotalWheelLoad = -gCurRacerParams->bodyMass * 1.1f;
        gFrontAxleLoad = gFrontWheelLoad0 + gFrontWheelLoad1;
        gRearAxleLoad = gRearWheelLoad0 + gRearWheelLoad1;
        if (gFrontAxleLoad + gRearAxleLoad < gTotalWheelLoad * 6.0f) {
            b = gTotalWheelLoad * 6.0f * FloatRecipSafe(gFrontAxleLoad + gRearAxleLoad);
            gFrontWheelLoad0 *= b;
            gFrontWheelLoad1 *= b;
            gRearWheelLoad0 *= b;
            gRearWheelLoad1 *= b;
        }

        /* Throttle/steer weight transfer onto the four wheels. */
        b = racer->longAccel * 0.455f;
        if (b > 1.0f) {
            b = 1.0f;
        } else if (b < -0.9f) {
            b = -0.9f;
        }
        c = racer->forwardSpeed * 0.0036525426f;
        if (c > 1.0f) {
            c = 1.0f;
        } else if (c < -1.0f) {
            c = -1.0f;
        }
        if (b < 0.0f) {
            c *= b + 1.0f;
        }
        b += c;
        if (b > 1.0f) {
            b = 1.0f;
        } else if (b < -1.0f) {
            b = -1.0f;
        }
        gFrontAxleBaseLoad = gTotalWheelLoad * 0.0f + (1.0f - b) * 0.5f * gTotalWheelLoad;
        gRearAxleBaseLoad = gTotalWheelLoad - gFrontAxleBaseLoad;
        gWheelLoad0 = gFrontAxleBaseLoad * 0.5f;
        gWheelLoad1 = gWheelLoad0;
        gWheelLoad2 = gRearAxleBaseLoad * 0.5f;
        gWheel3Load = gWheelLoad2;
        gWheelLoad0 = racer->wheelLoad[0] * 0.75f + gWheelLoad0 * 0.25f;
        gWheelLoad1 = racer->wheelLoad[1] * 0.75f + gWheelLoad1 * 0.25f;
        gWheelLoad2 = racer->wheelLoad[2] * 0.75f + gWheelLoad2 * 0.25f;
        gWheel3Load = racer->wheelLoad[3] * 0.75f + gWheel3Load * 0.25f;
        racer->wheelLoad[0] = gWheelLoad0;
        racer->wheelLoad[1] = gWheelLoad1;
        racer->wheelLoad[2] = gWheelLoad2;
        racer->wheelLoad[3] = gWheel3Load;
        gWheel0GripLoad = -gWheelLoad0 * 0.91f;
        gWheel1GripLoad = -gWheelLoad1 * 0.91f;
        gWheel2GripLoad = -gWheelLoad2 * 0.91f;
        gWheelForce3 = -gWheel3Load * 0.91f;
        gFrontAxleForce = gWheel0GripLoad + gWheel1GripLoad;
        gRearAxleForce = gWheel2GripLoad + gWheelForce3;
        gTotalAxleForce = gFrontAxleForce + gRearAxleForce;
        gFrontAxleBaseLoad = -gFrontAxleForce * 1.1f;
        gRearAxleBaseLoad = -gRearAxleForce * 1.1f;
        gTotalLoadRecip = FloatRecipSafe(gTotalAxleForce);
        j = racer->grip[0] * racer->grip[0];
        gLateralAccel *= j * 0.75f + 0.25f;
        gCorneringForce.x = gLateralAccel * gPhysCos;
        gCorneringForce.y = 0.0f;
        gCorneringForce.z = -gLateralAccel * gPhysSin;
        gRacerForce.x = gLateralAccel * gTotalAxleForce * gCurRacerMtx->m[0][0];
        gRacerForce.y = 0.0f;
        gRacerForce.z = gLateralAccel * gTotalAxleForce * gCurRacerMtx->m[2][0];
        gRacerForce.x -= gSideDragForce * gCurRacerMtx->m[0][0] + gFwdDragForce * gCurRacerMtx->m[0][2];
        gRacerForce.z -= gSideDragForce * gCurRacerMtx->m[2][0] + gFwdDragForce * gCurRacerMtx->m[2][2];
        if (racer->vel.y < 0.0f) {
            if (racer->airTime >= 5) {
                if (racer->vel.y < -273.77777f) {
                    racer->vel.y = -273.77777f;
                }
            }
        }
        gBodyTorque.x = 0.0f;
        gBodyTorque.y = 0.0f;
        gBodyTorque.z = 0.0f;
        gFwdDragSum = 0.0f;
        if (gFwdDragForce > 0.0f) {
            gFwdDragSum += gFwdDragForce;
        }
        gGripSum = 0.0f;
        gLongAccelBias = 0.0f;

        /* Front axle. */
        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gFrontWheelsDown != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            gAxleGripPeak = 0.0f;
            gAxleGripSlide = 0.0f;
            gAxleRollDrag = 0.0f;
            gPhysScratch = 0.0f;
            if (gCurWheel->flags & 0x80000000) {
                n = gCurWheel->surface;
                gRacerGroundNormal.x += gCurWheel->normal.x;
                gRacerGroundNormal.y += gCurWheel->normal.y;
                gRacerGroundNormal.z += gCurWheel->normal.z;
                c = -gCurWheel->suspLen * gCurRacerParams->frontSpring;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gFrontWheelLoad0 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                    gPhysScratch += c;
                    gBodyTorque.z -= q * 0.5f * gCurRacerParams->frontHalfTrack;
                } else {
                    q = gFrontWheelLoad0 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->frontMass * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                    gBodyTorque.z -= q * gCurRacerParams->frontHalfTrack;
                }
            } else {
                fr1 = gFrontWheelLoad0 * 0.91f;
                gRacerForce.y += (fr1 - gCurRacerParams->frontMass) * 1.375f;
                q = (fr1 - 2.0f * gCurRacerParams->frontMass) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                gBodyTorque.z -= q * gCurRacerParams->frontHalfTrack;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                n = gCurWheelPair->surface;
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                c = -gCurWheelPair->suspLen * gCurRacerParams->frontSpring;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gFrontWheelLoad1 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                    gPhysScratch += c;
                    gBodyTorque.z += q * 0.5f * gCurRacerParams->frontHalfTrack;
                } else {
                    q = gFrontWheelLoad1 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->frontMass * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                    gBodyTorque.z += q * gCurRacerParams->frontHalfTrack;
                }
            } else {
                fr2 = gFrontWheelLoad1 * 0.91f;
                gRacerForce.y += (fr2 - gCurRacerParams->frontMass) * 1.375f;
                q = (fr2 - 2.0f * gCurRacerParams->frontMass) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
                gBodyTorque.z += q * gCurRacerParams->frontHalfTrack;
            }
            bscale = gInvFrontContacts;
            gRacerGroundNormal.x *= bscale;
            gRacerGroundNormal.y *= bscale;
            gRacerGroundNormal.z *= bscale;
            gAxleGripPeak *= bscale;
            gAxleGripSlide *= bscale;
            gAxleRollDrag *= bscale;
            gRacerForce.y += gPhysScratch * gCurRacerMtx->m[1][1];
            gPhysSin = AngleSinCosLerp(racer->steerAngle, &gPhysCos);
            rx = racer->sideSpeed + racer->angVel.y * gCurRacerParams->frontAxleZ;
            w = racer->forwardSpeed;
            gLocalVel.x = rx * gPhysCos - w * gPhysSin;
            gLocalVel.z = rx * gPhysSin + w * gPhysCos;
            q = gCorneringForce.x * gRacerGroundNormal.x + gCorneringForce.z * gRacerGroundNormal.z;
            gPhysScratch = -gFrontAxleBaseLoad + 2.0f * gCurRacerParams->frontMass * 1.1f;
            if (q < 0.0f) {
                gPhysScratch -= q * gFrontAxleForce;
            }
            q = racer->vel.x * gRacerGroundNormal.x + racer->vel.y * gRacerGroundNormal.y + racer->vel.z * gRacerGroundNormal.z;
            if (q < 0.0f) {
                gPhysScratch -= q * gFrontAxleForce;
            }
            gAxleForce.x = 0.0f;
            gAxleForce.y = 0.0f;
            gAxleForce.z = 0.0f;
            gEngineTorque = 0.0f;
            gRacerForce.y += (gFrontWheelLoad0 + gFrontWheelLoad1) * gRacerGroundNormal.y;
            gTotalWheelLoad = -gFrontAxleBaseLoad;
            gTotalWheelLoad += gFrontWheelsDown * gCurRacerParams->frontMass * 1.1f;
            j = gTotalWheelLoad * gRacerGroundNormal.x;
            w = gTotalWheelLoad * gRacerGroundNormal.z;
            b = j * gCurRacerInvMtx->m[0][0] + w * gCurRacerInvMtx->m[0][2];
            q = j * gCurRacerInvMtx->m[1][0] + w * gCurRacerInvMtx->m[1][2];
            w = j * gCurRacerInvMtx->m[2][0] + w * gCurRacerInvMtx->m[2][2];
            rx = b * gPhysCos - w * gPhysSin;
            w = b * gPhysSin + w * gPhysCos;
            if (gCurWheel->spin != 0.0f) {
                b = rx * gPhysCos + w * gPhysSin;
            } else {
                b = 0.0f;
            }
            gRacerForce.x += b * gCurRacerMtx->m[0][0] + q * gCurRacerMtx->m[0][1];
            dz3 = b * gCurRacerMtx->m[2][0] + q * gCurRacerMtx->m[2][1];
            gAxleForce.z += w * gPhysCos - rx * gPhysSin;
            gAxleForce.x -= gLateralAccel * gTotalAxleForce * 0.5f * gPhysCos;
            gAxleForce.z += gLateralAccel * gTotalAxleForce * 0.5f * gPhysSin;
            gRacerForce.z += dz3;
            if (racer->grip[0] < 0.95f) {
                gAxleGrip = racer->grip[0] * 1.052f * (gAxleGripPeak - gAxleGripSlide) + gAxleGripSlide;
            } else {
                gAxleGrip = gAxleGripPeak;
            }
            rx = racer->grip[0] * gLocalVel.x * gFrontAxleForce;
            gGripSum += gAxleGrip;
            b = gTotalWheelLoad * gAxleGrip;
            if (rx < 0.0f) {
                b = -b;
                if (b < rx) {
                    b = rx;
                }
            } else if (rx > 0.0f) {
                if (rx < b) {
                    b = rx;
                }
            } else {
                b = 0.0f;
            }
            gAxleForce.x -= b * gPhysCos;
            gAxleForce.z += b * gPhysSin;
            w = gLocalVel.z * gFrontAxleForce;
            if (gFrontBrakeTorque > 0.0f) {
                w += gAxleForce.z;
            }
            if (gCurWheel->spin == 0.0f && gFrontBrakeTorque > 0.0f) {
                b = gTotalWheelLoad * gAxleGrip;
            } else {
                b = gFrontBrakeTorque * FloatRecipSafe(gCurWheel->radius) + gTotalWheelLoad * gAxleRollDrag;
            }
            if (w < 0.0f) {
                b = -b;
                if (b < w) {
                    b = w;
                }
            } else if (w > 0.0f) {
                if (w < b) {
                    b = w;
                }
            } else {
                b = 0.0f;
            }
            gAxleForce.x -= b * gPhysSin;
            gAxleForce.z -= b * gPhysCos;
            rx = gAxleForce.x * 0.67f;
            rx *= rx;
            w = gAxleForce.z;
            if (w < 0.0f) {
                w *= 0.67f;
            } else {
                w *= 0.8f;
            }
            w *= w;
            b = gPhysScratch * gAxleGrip * boost;
            c = b * b;
            if (rx + w < c) {
                if (racer->grip[0] >= 0.95f) {
                    racer->grip[0] = 1.0f;
                } else {
                    b = 0.98f - (boost - 1.0f) * 0.1f;
                    racer->grip[0] = b * racer->grip[0] + (1.0f - b);
                    if (racer->grip[0] > 1.0f) {
                        racer->grip[0] = 1.0f;
                    }
                }
                if (c * 0.94f < rx + w
                    || (gCurWheel->surface >= 3 && gCurWheelPair->surface >= 3 && racer->grip[0] < 0.95f) || ((gCurWheel->surface < 3 || gCurWheelPair->surface < 3) && racer->grip[0] < 0.65f)) {
                    if (gAxleForce.z < 0.0f) {
                        gCurWheel->flags |= 0x20;
                        gCurWheelPair->flags |= 0x20;
                    }
                    if (w * 1.5f <= rx) {
                        gCurWheel->flags |= 4;
                        gCurWheelPair->flags |= 4;
                    } else if (rx * 1.5f <= w) {
                        gCurWheel->flags |= 8;
                        gCurWheelPair->flags |= 8;
                    } else {
                        gCurWheel->flags |= 0xC;
                        gCurWheelPair->flags |= 0xC;
                    }
                }
            } else {
                fr3 = sqrtf(rx + w);
                c = b * FloatRecipSafe(fr3);
                if (racer->grip[0] < c) {
                    b = 0.98f - (boost - 1.0f) * 0.1f;
                    racer->grip[0] = b * racer->grip[0] + (1.0f - b) * c;
                } else {
                    b = (boost - 1.0f) * 0.1f + 0.69f;
                    racer->grip[0] = b * racer->grip[0] + (1.0f - b) * c;
                }
                if (gAxleForce.z < 0.0f) {
                    gCurWheel->flags |= 0x20;
                    gCurWheelPair->flags |= 0x20;
                }
                if (w * 1.5f <= rx) {
                    gCurWheel->flags |= 4;
                    gCurWheelPair->flags |= 4;
                } else if (rx * 1.5f <= w) {
                    gCurWheel->flags |= 8;
                    gCurWheelPair->flags |= 8;
                } else {
                    gCurWheel->flags |= 0xC;
                    gCurWheelPair->flags |= 0xC;
                }
                gAxleForce.x *= c;
                gAxleForce.z *= c;
            }
            gEngineTorque -= gAxleForce.z;
            if (gEngineTorque < 0.0f) {
                gEngineTorque = 0.0f;
            }
            if (gCurWheel->flags & 8) {
                w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f * gCurRacerParams->frontWheelInertia * FloatRecipSafe(gCurWheel->radius) + gEngineTorque;
                b = gFrontBrakeTorque * FloatRecipSafe(gCurWheel->radius);
                if (w < 0.0f) {
                    b = -b;
                } else if (w == 0.0f) {
                    b = 0.0f;
                }
                if (b < 0.0f) {
                    if (b < w) {
                        b = w;
                    }
                } else if (b > 0.0f) {
                    if (w < b) {
                        b = w;
                    }
                }
                gEngineTorque -= b;
            }
            j = gEngineTorque * gCurWheel->radius * gCurRacerParams->frontTorqueSplit * 0.5f;
            gCurWheel->spin += j * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
            gRacerForce.x += gAxleForce.x * gCurRacerMtx->m[0][0] + gAxleForce.z * gCurRacerMtx->m[0][2];
            gRacerForce.y += gAxleForce.x * gCurRacerMtx->m[1][0] + gAxleForce.z * gCurRacerMtx->m[1][2];
            gRacerForce.z += gAxleForce.x * gCurRacerMtx->m[2][0] + gAxleForce.z * gCurRacerMtx->m[2][2];
            if (gAxleForce.z < 0.0f) {
                gFwdDragSum -= gAxleForce.z;
            }
        } else {
            if (racer->grip[0] >= 0.95f) {
                racer->grip[0] = 1.0f;
            } else {
                racer->grip[0] = racer->grip[0] * 0.98f + (1.0f - 0.98f);
                if (racer->grip[0] > 1.0f) {
                    racer->grip[0] = 1.0f;
                }
            }
            fr0 = gCurRacerParams->frontMass * 2.2f;
            o2 = gFrontWheelLoad0 + gFrontWheelLoad1 - fr0;
            gPhysScratch = fr0;
            gRacerForce.y += o2 * 1.25125f;
            if (gWheelsDown != 0) {
                gBodyTorque.x += o2 * gCurRacerParams->wheelbase;
            } else {
                q = -fr0;
                gBodyTorque.x += q * gCurRacerParams->frontAxleZ;
            }
            gCurWheel->spin *= 0.98f;
            gCurWheelPair->spin *= 0.98f;
            w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
            b = gFrontBrakeTorque * gCurRacerParams->frontTorqueSplit * 0.5f;
            if (w < 0.0f) {
                b = -b;
            } else if (w == 0.0f) {
                b = 0.0f;
            }
            if (b < 0.0f) {
                if (b < w) {
                    b = w;
                }
            } else if (b > 0.0f) {
                if (w < b) {
                    b = w;
                }
            }
            gCurWheel->spin -= b * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
        }

        /* Rear axle. */
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (gRearContacts != 0) {
            gRacerGroundNormal.x = 0.0f;
            gRacerGroundNormal.y = 0.0f;
            gRacerGroundNormal.z = 0.0f;
            gAxleGripPeak = 0.0f;
            gAxleGripSlide = 0.0f;
            gAxleRollDrag = 0.0f;
            gPhysScratch = 0.0f;
            if (gCurWheel->flags & 0x80000000) {
                n = gCurWheel->surface;
                gRacerGroundNormal.x += gCurWheel->normal.x;
                gRacerGroundNormal.y += gCurWheel->normal.y;
                gRacerGroundNormal.z += gCurWheel->normal.z;
                c = -gCurWheel->suspLen * gCurRacerParams->rearSpring;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gRearWheelLoad0 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                    gPhysScratch += c;
                    gBodyTorque.z -= q * 0.5f * gCurRacerParams->rearHalfTrack;
                } else {
                    q = gRearWheelLoad0 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->rearMass * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                    gBodyTorque.z -= q * gCurRacerParams->rearHalfTrack;
                }
            } else {
                fr4 = gRearWheelLoad0 * 0.91f;
                gRacerForce.y += (fr4 - gCurRacerParams->rearMass) * 1.375f;
                q = (fr4 - 2.0f * gCurRacerParams->rearMass) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                gBodyTorque.z -= q * gCurRacerParams->rearHalfTrack;
            }
            if (gCurWheelPair->flags & 0x80000000) {
                n = gCurWheelPair->surface;
                gRacerGroundNormal.x += gCurWheelPair->normal.x;
                gRacerGroundNormal.y += gCurWheelPair->normal.y;
                gRacerGroundNormal.z += gCurWheelPair->normal.z;
                c = -gCurWheelPair->suspLen * gCurRacerParams->rearSpring;
                gAxleRollDrag += gSurfaceGrip[n].z + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].z;
                gAxleGripPeak += gSurfaceGrip[n].x + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].x;
                gAxleGripSlide += gSurfaceGrip[n].y + gCurRacerParams->tyreAdjust * gSurfaceGripTyreAdj[n].y;
                if (c > 0.0f) {
                    q = gRearWheelLoad1 * gCurRacerInvMtx->m[1][1] + c;
                    gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                    gPhysScratch += c;
                    gBodyTorque.z += q * 0.5f * gCurRacerParams->rearHalfTrack;
                } else {
                    q = gRearWheelLoad1 * gCurRacerInvMtx->m[1][1] - gCurRacerParams->rearMass * 1.1f;
                    gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                    gBodyTorque.z += q * gCurRacerParams->rearHalfTrack;
                }
            } else {
                fr5 = gRearWheelLoad1 * 0.91f;
                gRacerForce.y += (fr5 - gCurRacerParams->rearMass) * 1.375f;
                q = (fr5 - 2.0f * gCurRacerParams->rearMass) * 1.375f;
                gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
                gBodyTorque.z += q * gCurRacerParams->rearHalfTrack;
            }
            spd = gRearWheelsDownRecip;
            gRacerGroundNormal.x *= spd;
            gRacerGroundNormal.y *= spd;
            gRacerGroundNormal.z *= spd;
            gAxleGripPeak *= spd;
            gAxleGripSlide *= spd;
            gRacerForce.y += gPhysScratch * gCurRacerMtx->m[1][1];
            gLocalVel.x = racer->sideSpeed + racer->angVel.y * gCurRacerParams->rearAxleZ;
            gLocalVel.z = racer->forwardSpeed;
            q = gCorneringForce.x * gRacerGroundNormal.x + gCorneringForce.z * gRacerGroundNormal.z;
            gAxleRollDrag *= spd;
            gPhysScratch = -gRearAxleBaseLoad + 2.0f * gCurRacerParams->rearMass * 1.1f;
            if (q < 0.0f) {
                gPhysScratch -= q * gRearAxleForce;
            }
            q = racer->vel.x * gRacerGroundNormal.x + racer->vel.y * gRacerGroundNormal.y + racer->vel.z * gRacerGroundNormal.z;
            if (q < 0.0f) {
                gPhysScratch -= q * gRearAxleForce;
            }
            gAxleForce.x = 0.0f;
            gAxleForce.y = 0.0f;
            gAxleForce.z = 0.0f;
            gEngineTorque = 0.0f;
            if (racer->grip[1] < 0.95f) {
                gAxleGrip = racer->grip[1] * 1.052f * (gAxleGripPeak - gAxleGripSlide) + gAxleGripSlide;
            } else {
                gAxleGrip = gAxleGripPeak;
            }
            gRacerForce.y += (gRearWheelLoad0 + gRearWheelLoad1) * gRacerGroundNormal.y;
            gTotalWheelLoad = -gRearAxleBaseLoad;
            gTotalWheelLoad += gRearContacts * gCurRacerParams->rearMass * 1.1f;
            b = gTotalWheelLoad * gRacerGroundNormal.x;
            w = gTotalWheelLoad * gRacerGroundNormal.z;
            rx = b * gCurRacerInvMtx->m[0][0] + w * gCurRacerInvMtx->m[0][2];
            q = b * gCurRacerInvMtx->m[1][0] + w * gCurRacerInvMtx->m[1][2];
            gGripSum += gAxleGrip;
            w = b * gCurRacerInvMtx->m[2][0] + w * gCurRacerInvMtx->m[2][2];
            if (gCurWheel->spin == 0.0f) {
                rx = 0.0f;
            }
            gRacerForce.x += rx * gCurRacerMtx->m[0][0] + q * gCurRacerMtx->m[0][1];
            gRacerForce.z += rx * gCurRacerMtx->m[2][0] + q * gCurRacerMtx->m[2][1];
            gAxleForce.z += w;
            b = gDriveTorque * FloatRecipSafe(gCurWheel->radius);
            gAxleForce.z += b;
            rx = racer->grip[1] * gLocalVel.x * gRearAxleForce;
            gEngineTorque += b;
            b = gTotalWheelLoad * gAxleGrip;
            if (rx < 0.0f) {
                b = -b;
                if (b < rx) {
                    b = rx;
                }
            } else if (rx > 0.0f) {
                if (rx < b) {
                    b = rx;
                }
            } else {
                b = 0.0f;
            }
            g2 = gLocalVel.z * gRearAxleForce;
            gAxleForce.x -= b;
            if (gRearBrakeTorque > 0.0f) {
                g2 += gAxleForce.z;
            }
            if (gCurWheel->spin == 0.0f && gRearBrakeTorque > 0.0f) {
                b = gTotalWheelLoad * gAxleGrip;
            } else {
                b = gRearBrakeTorque * FloatRecipSafe(gCurWheel->radius) + gTotalWheelLoad * gAxleRollDrag;
            }
            if (g2 < 0.0f) {
                b = -b;
                if (b < g2) {
                    b = g2;
                }
            } else if (g2 > 0.0f) {
                if (g2 < b) {
                    b = g2;
                }
            } else {
                b = 0.0f;
            }
            gAxleForce.z -= b;
            gAxleForce.x -= gLateralAccel * gTotalAxleForce * 0.5f;
            rx = gAxleForce.x * 0.67f;
            rx *= rx;
            w = gAxleForce.z;
            if (w < 0.0f) {
                w *= 0.67f;
            } else {
                w *= 0.8f;
            }
            w *= w;
            b = gPhysScratch * gAxleGrip * boost;
            if (racer->flags & 0x800000) {
                b *= 0.67f;
            } else if (racer->flags & 0x400000) {
                b *= 2.5f;
            }
            c = b * b;
            if (rx + w < c) {
                if (racer->grip[1] >= 0.95f) {
                    racer->grip[1] = 1.0f;
                } else {
                    b = 0.98f - (boost - 1.0f) * 0.1f;
                    racer->grip[1] = b * racer->grip[1] + (1.0f - b);
                    if (racer->grip[1] > 1.0f) {
                        racer->grip[1] = 1.0f;
                    }
                }
                if (c * 0.94f < rx + w
                    || (gCurWheel->surface >= 3 && gCurWheelPair->surface >= 3 && racer->grip[1] < 0.95f) || ((gCurWheel->surface < 3 || gCurWheelPair->surface < 3) && racer->grip[1] < 0.65f)) {
                    if (gAxleForce.z < 0.0f) {
                        gCurWheel->flags |= 0x20;
                        gCurWheelPair->flags |= 0x20;
                    }
                    if (w * 1.5f <= rx) {
                        gCurWheel->flags |= 4;
                        gCurWheelPair->flags |= 4;
                    } else if (rx * 1.5f <= w) {
                        if (gAxleForce.z > 0.0f) {
                            gCurWheel->flags |= 0x18;
                            gCurWheelPair->flags |= 0x18;
                        } else {
                            gCurWheel->flags |= 8;
                            gCurWheelPair->flags |= 8;
                        }
                    } else {
                        gCurWheel->flags |= 4;
                        gCurWheelPair->flags |= 4;
                        if (gAxleForce.z > 0.0f) {
                            gCurWheel->flags |= 0x18;
                            gCurWheelPair->flags |= 0x18;
                        } else {
                            gCurWheel->flags |= 8;
                            gCurWheelPair->flags |= 8;
                        }
                    }
                }
            } else {
                slip = sqrtf(rx + w);
                c = b * FloatRecipSafe(slip);
                if (racer->grip[1] < c) {
                    j = 0.98f - (boost - 1.0f) * 0.1f;
                    racer->grip[1] = j * racer->grip[1] + (1.0f - j) * c;
                } else {
                    b = (boost - 1.0f) * 0.1f + 0.69f;
                    racer->grip[1] = b * racer->grip[1] + (1.0f - b) * c;
                }
                if (gAxleForce.z < 0.0f) {
                    gCurWheel->flags |= 0x20;
                    gCurWheelPair->flags |= 0x20;
                }
                if (w * 1.5f <= rx) {
                    gCurWheel->flags |= 4;
                    gCurWheelPair->flags |= 4;
                } else if (rx * 1.5f <= w) {
                    if (gAxleForce.z > 0.0f) {
                        gCurWheel->flags |= 0x18;
                        gCurWheelPair->flags |= 0x18;
                    } else {
                        gCurWheel->flags |= 8;
                        gCurWheelPair->flags |= 8;
                    }
                } else {
                    gCurWheel->flags |= 4;
                    gCurWheelPair->flags |= 4;
                    if (gAxleForce.z > 0.0f) {
                        gCurWheel->flags |= 0x18;
                        gCurWheelPair->flags |= 0x18;
                    } else {
                        gCurWheel->flags |= 8;
                        gCurWheelPair->flags |= 8;
                    }
                }
                gAxleForce.x *= c;
                gAxleForce.z *= c;
            }
            gEngineTorque -= gAxleForce.z;
            if (gEngineTorque < 0.0f) {
                gEngineTorque = 0.0f;
            }
            if (gCurWheel->flags & 8) {
                g2 = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f * gCurRacerParams->rearWheelInertia * FloatRecipSafe(gCurWheel->radius) + gEngineTorque;
                b = gRearBrakeTorque * FloatRecipSafe(gCurWheel->radius);
                if (g2 < 0.0f) {
                    b = -b;
                } else if (g2 == 0.0f) {
                    b = 0.0f;
                }
                if (b < 0.0f) {
                    if (b < g2) {
                        b = g2;
                    }
                } else if (b > 0.0f) {
                    if (g2 < b) {
                        b = g2;
                    }
                }
                gEngineTorque -= b;
            }
            b = gEngineTorque * gCurWheel->radius * gCurRacerParams->rearTorqueSplit * 0.5f;
            gCurWheel->spin += b * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
            if (((gCurWheel->flags >> 4) & 1) & (b > 0.0f)) {
                if (racer->gear > 0) {
                    c = 572.95776f;
                    c *= gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio;
                    gRpmWork = gLocalVel.z * FloatRecipSafe(gCurWheel->radius) * c;
                    if (gRpmWork >= 4500.0f) {
                        gCurWheel->flags &= ~0x18;
                        gCurWheelPair->flags &= ~0x18;
                    }
                }
            }
            gRacerForce.x += gAxleForce.x * gCurRacerMtx->m[0][0] + gAxleForce.z * gCurRacerMtx->m[0][2];
            gRacerForce.y += gAxleForce.x * gCurRacerMtx->m[1][0] + gAxleForce.z * gCurRacerMtx->m[1][2];
            gRacerForce.z += gAxleForce.x * gCurRacerMtx->m[2][0] + gAxleForce.z * gCurRacerMtx->m[2][2];
        } else {
            if (racer->grip[1] >= 0.95f) {
                racer->grip[1] = 1.0f;
            } else {
                racer->grip[1] = racer->grip[1] * 0.98f + (1.0f - 0.98f);
                if (racer->grip[1] > 1.0f) {
                    racer->grip[1] = 1.0f;
                }
            }
            ax2 = gCurRacerParams->rearMass * 2.2f;
            a3 = gRearWheelLoad0 + gRearWheelLoad1 - ax2;
            gPhysScratch = ax2;
            gRacerForce.y += a3 * 1.25125f;
            if (gWheelsDown != 0) {
                gBodyTorque.x -= a3 * gCurRacerParams->wheelbase;
            } else {
                q = -ax2;
                gBodyTorque.x += q * gCurRacerParams->rearAxleZ;
            }
            gCurWheel->spin *= 0.98f;
            gCurWheelPair->spin *= 0.98f;
            if (gDriveTorque >= gRearBrakeTorque) {
                if (gDriveTorque > 0.0f) {
                    gCurWheel->flags |= 0x10;
                    gCurWheelPair->flags |= 0x10;
                }
                b = (gDriveTorque - gRearBrakeTorque) * gCurRacerParams->rearTorqueSplit * 0.5f;
            } else {
                gCurWheel->flags |= 0x20;
                gCurWheelPair->flags |= 0x20;
                w = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
                b = (gRearBrakeTorque - gDriveTorque) * gCurRacerParams->rearTorqueSplit * 0.5f;
                if (w < 0.0f) {
                    b = -b;
                } else if (w == 0.0f) {
                    b = 0.0f;
                }
                if (b < 0.0f) {
                    if (b < w) {
                        b = w;
                    }
                } else if (b > 0.0f) {
                    if (w < b) {
                        b = w;
                    }
                }
                b = -b;
            }
            gCurWheel->spin += b * 0.3f;
            gCurWheelPair->spin = gCurWheel->spin;
        }

        /* Yaw damping from the tyre grip difference. */
        if (gFrontWheelsDown != 0 && gRearContacts != 0 && !(racer->flags & 0x10)) {
            gGripSum *= 0.5f;
            racer->angVel.y *= 1.0f - gGripSum * 0.08f;
            b = racer->grip[0] - racer->grip[1];
            if (b > 0.0f) {
                b *= racer->steer * 0.005f;
                if (racer->forwardSpeed > 0.0f) {
                    racer->angVel.y += b;
                } else {
                    racer->angVel.y -= b;
                }
                if (racer->angVel.y > 0.18f) {
                    racer->angVel.y = 0.18f;
                }
                if (racer->angVel.y < -0.18f) {
                    racer->angVel.y = -0.18f;
                }
            }
            j = racer->grip[0] * racer->grip[0];
            gSteerRadians *= j * 0.75f + 0.25f;
            gTurnCurvature = -gCurRacerParams->invWheelbase * gSteerRadians;
            gSteerRadians = -gPhysicsStep * racer->forwardSpeed * gTurnCurvature * 6.8356525e8f;
            racer->angle[1] += gSteerRadians;
        }
        if (gWheelsDown != 0) {
            if ((racer->flags & 2) && gFrontWheelsDown != 0) {
                gPhysSin = AngleSinCosLerp(racer->steerAngle, &gPhysCos);
                gRacerGroundNormal.x = gCurRacerMtx->m[0][0] * gPhysCos - gCurRacerMtx->m[0][2] * gPhysSin;
                gRacerGroundNormal.y = gCurRacerMtx->m[1][0] * gPhysCos - gCurRacerMtx->m[1][2] * gPhysSin;
                gRacerGroundNormal.z = gCurRacerMtx->m[2][0] * gPhysCos - gCurRacerMtx->m[2][2] * gPhysSin;
                if (racer->groundedWheels & 1) {
                    gCurWheel = &racer->wheel[0];
                    j = gCurWheel->normal.x * gRacerGroundNormal.x + gCurWheel->normal.y * gRacerGroundNormal.y + gCurWheel->normal.z * gRacerGroundNormal.z;
                    if (j > 0.7071f) {
                        j = 1.4142f - j;
                    }
                    gFrontScrubSum += j * 1.4142271f;
                }
                if (racer->groundedWheels & 2) {
                    gCurWheel = &racer->wheel[1];
                    j = gCurWheel->normal.x * gRacerGroundNormal.x + gCurWheel->normal.y * gRacerGroundNormal.y + gCurWheel->normal.z * gRacerGroundNormal.z;
                    if (j > 0.7071f) {
                        j = 1.4142f - j;
                    }
                    gFrontScrubSum += j * 1.4142271f;
                }
            }
            if (gWheelsDown < 3) {
                j = gAvgWheelNormal.x * gCurRacerInvMtx->m[0][0] + gAvgWheelNormal.y * gCurRacerInvMtx->m[0][1] + gAvgWheelNormal.z * gCurRacerInvMtx->m[0][2];
                q = gAvgWheelNormal.x * gCurRacerInvMtx->m[1][0] + gAvgWheelNormal.y * gCurRacerInvMtx->m[1][1] + gAvgWheelNormal.z * gCurRacerInvMtx->m[1][2];
                w = gAvgWheelNormal.x * gCurRacerInvMtx->m[2][0] + gAvgWheelNormal.y * gCurRacerInvMtx->m[2][1] + gAvgWheelNormal.z * gCurRacerInvMtx->m[2][2];
                j = AngleSinLerp(AngleAtan2Lerp(j, q));
                c = AngleSinLerp(AngleAtan2Lerp(w, q));
                q = (gCurRacerParams->bodyMass + gCurRacerParams->frontMass + gCurRacerParams->rearMass) * 0.66f;
                if (j > 0.0f) {
                    if (!(racer->groundedWheels & 5) && gBodyTorque.z <= 0.0f) {
                        gBodyTorque.z += j * q * 0.5f * (gCurRacerParams->frontHalfTrack + gCurRacerParams->rearHalfTrack);
                    }
                } else if (j < 0.0f && !(racer->groundedWheels & 0xA) && gBodyTorque.z >= 0.0f) {
                    gBodyTorque.z += j * q * 0.5f * (gCurRacerParams->frontHalfTrack + gCurRacerParams->rearHalfTrack);
                }
                if (c > 0.0f) {
                    if (!(racer->groundedWheels & 3) && gBodyTorque.x >= 0.0f) {
                        gBodyTorque.x -= c * q * gCurRacerParams->wheelbase;
                    }
                } else if (c < 0.0f && !(racer->groundedWheels & 0xC) && gBodyTorque.x <= 0.0f) {
                    gBodyTorque.x -= c * q * gCurRacerParams->wheelbase;
                }
            }
        } else {
            if ((racer->angVel.x < 0.0f) == (gBodyTorque.x < 0.0f)) {
                gBodyTorque.x *= 0.5f;
            } else if (racer->angVel.x > 0.0f) {
                j = gCurRacerParams->pitchDamping * -0.05f * racer->angVel.x;
                if (j < gBodyTorque.x) {
                    gBodyTorque.x = j;
                }
            }
            if ((racer->angVel.z < 0.0f) == (gBodyTorque.z < 0.0f)) {
                gBodyTorque.z *= 0.25f;
            } else {
                j = gCurRacerParams->rollDamping * -0.2f * racer->angVel.z;
                tq = j;
                if (tq < 0.0f) {
                    tq = -tq;
                }
                if (gBodyTorque.z < 0.0f ? -gBodyTorque.z < tq : gBodyTorque.z < tq) {
                    gBodyTorque.z = j;
                }
            }
        }

        /* Boost push. */
        if (racer->flags & 0x1000) {
            if (gRearContacts != 0) {
                b = racer->throttle + 0.5f;
                if (b > 1.0f) {
                    b = 1.0f;
                }
                if (racer->flags & 0x01000000) {
                    b *= 54.755554f;
                } else {
                    b *= 39.11111f;
                }
                c = RacerTopSpeed(racer);
                if (c < racer->forwardSpeed + b) {
                    b = c - racer->forwardSpeed;
                    if (b < 0.0f) {
                        b = 0.0f;
                    }
                }
                sc = b * gTotalAxleForce;
                gRacerForce.x += sc * gCurRacerMtx->m[0][2];
                gRacerForce.y += sc * gCurRacerMtx->m[1][2];
                gRacerForce.z += sc * gCurRacerMtx->m[2][2];
            }
            racer->flags &= 0xFEFFEFFF;
        }

        /* Integrate. */
        gAxleForce.x = gRacerForce.x * gCurRacerInvMtx->m[0][0] + gRacerForce.y * gCurRacerInvMtx->m[0][1] + gRacerForce.z * gCurRacerInvMtx->m[0][2];
        gAxleForce.y = gRacerForce.x * gCurRacerInvMtx->m[1][0] + gRacerForce.y * gCurRacerInvMtx->m[1][1] + gRacerForce.z * gCurRacerInvMtx->m[1][2];
        gLongAccelBias *= gTotalLoadRecip;
        gAxleForce.z = gRacerForce.x * gCurRacerInvMtx->m[2][0] + gRacerForce.y * gCurRacerInvMtx->m[2][1] + gRacerForce.z * gCurRacerInvMtx->m[2][2];
        if ((gAxleForce.x < 0.0f) == (racer->sideSpeed < 0.0f)) {
            if (racer->sideSpeed < 0.0f) {
                c = -racer->sideSpeed * 0.0036525426f;
            } else {
                c = racer->sideSpeed * 0.0036525426f;
            }
            if (c > 1.0f) {
                c = 1.0f;
            } else if (c < 0.05f) {
                c = 0.0f;
            }
            c = 1.0f - c;
            c *= c * c;
            c = 1.0f - c;
            gAxleForce.x *= -c;
            gRacerForce.x = gAxleForce.x * gCurRacerMtx->m[0][0] + gAxleForce.y * gCurRacerMtx->m[0][1] + gAxleForce.z * gCurRacerMtx->m[0][2];
            gRacerForce.y = gAxleForce.x * gCurRacerMtx->m[1][0] + gAxleForce.y * gCurRacerMtx->m[1][1] + gAxleForce.z * gCurRacerMtx->m[1][2];
            gRacerForce.z = gAxleForce.x * gCurRacerMtx->m[2][0] + gAxleForce.y * gCurRacerMtx->m[2][1] + gAxleForce.z * gCurRacerMtx->m[2][2];
        }
        racer->accel.x = gRacerForce.x * gTotalLoadRecip;
        racer->accel.y = gRacerForce.y * gTotalLoadRecip;
        racer->accel.z = gRacerForce.z * gTotalLoadRecip;
        racer->vel.x += gPhysicsStep * racer->accel.x;
        racer->vel.y += gPhysicsStep * racer->accel.y;
        racer->vel.z += gPhysicsStep * racer->accel.z;
        racer->angAccel.x = gBodyTorque.x * gCurRacerParams->invInertiaX;
        racer->angAccel.y = gBodyTorque.y * gCurRacerParams->invInertiaY;
        racer->angAccel.z = gBodyTorque.z * gCurRacerParams->invInertiaZ;
        racer->angVel.x += gPhysicsStep * racer->angAccel.x;
        racer->angVel.y += gPhysicsStep * racer->angAccel.y;
        racer->angVel.z += gPhysicsStep * racer->angAccel.z;
        if (racer->angVel.y > 0.18f) {
            racer->angVel.y = 0.18f;
        } else if (racer->angVel.y < -0.18f) {
            racer->angVel.y = -0.18f;
        }
        if (!(racer->flags & 0x10)) {
            b = racer->angVel.y;
            if (b < 0.0f) {
                b = -b;
            }
            if (b > 0.06f) {
                RacerStartSpinOut(racer, 1);
            }
        }
        if (gWheelsDown != 0) {
            if (gFrontWheelsDown != 0 && gRearContacts != 0) {
                gLocalVel.x = racer->vel.x * gCurRacerInvMtx->m[0][0] + racer->vel.y * gCurRacerInvMtx->m[0][1] + racer->vel.z * gCurRacerInvMtx->m[0][2];
                gLocalVel.y = racer->vel.x * gCurRacerInvMtx->m[1][0] + racer->vel.y * gCurRacerInvMtx->m[1][1] + racer->vel.z * gCurRacerInvMtx->m[1][2];
                gLocalVel.z = racer->vel.x * gCurRacerInvMtx->m[2][0] + racer->vel.y * gCurRacerInvMtx->m[2][1] + racer->vel.z * gCurRacerInvMtx->m[2][2];
                if (gLocalVel.y < 0.0f) {
                    j = gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                    j *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
                } else {
                    j = gCurRacerParams->frontRebound * gCurRacerParams->rearRebound;
                }
                gLocalVel.y *= j;
                racer->vel.x = gLocalVel.x * gCurRacerMtx->m[0][0] + gLocalVel.y * gCurRacerMtx->m[0][1] + gLocalVel.z * gCurRacerMtx->m[0][2];
                racer->vel.y = gLocalVel.x * gCurRacerMtx->m[1][0] + gLocalVel.y * gCurRacerMtx->m[1][1] + gLocalVel.z * gCurRacerMtx->m[1][2];
                racer->vel.z = gLocalVel.x * gCurRacerMtx->m[2][0] + gLocalVel.y * gCurRacerMtx->m[2][1] + gLocalVel.z * gCurRacerMtx->m[2][2];
            }
            if (racer->angVel.x > 0.0f) {
                racer->angVel.x *= gCurRacerParams->frontBump * gCurRacerParams->frontBump;
                racer->angVel.x *= gCurRacerParams->rearRebound * gCurRacerParams->rearRebound;
            } else {
                racer->angVel.x *= gCurRacerParams->frontRebound * gCurRacerParams->frontRebound;
                racer->angVel.x *= gCurRacerParams->rearBump * gCurRacerParams->rearBump;
            }
            if ((racer->angVel.z < 0.0f) == (racer->angle[2] < 0.0f)
                || (racer->angVel.z > 0.0f && (racer->groundedWheels & 5))
                || (racer->angVel.z < 0.0f && (racer->groundedWheels & 0xA))) {
                racer->angVel.z *= gCurRacerParams->frontBump * gCurRacerParams->rearBump;
                racer->angVel.z *= gCurRacerParams->frontRebound * gCurRacerParams->rearRebound;
            }
        }

        /* Suspension. */
        b = racer->angVel.x;
        c = racer->angVel.z;
        gCurWheel = &racer->wheel[0];
        q = racer->vel.x * gCurRacerInvMtx->m[1][0] + racer->vel.y * gCurRacerInvMtx->m[1][1] + racer->vel.z * gCurRacerInvMtx->m[1][2];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->frontBump;
            } else {
                gPhysScratch *= gCurRacerParams->frontRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = b * gCurRacerBody->frontZ - c * gCurWheel->localX + q;
        gAxleForce.y = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * gAxleForce.y;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && gPhysScratch < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[1];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->frontBump;
            } else {
                gPhysScratch *= gCurRacerParams->frontRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = b * gCurRacerBody->frontZ - c * gCurWheel->localX + q;
        gAxleForce.y = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * gAxleForce.y;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && gPhysScratch < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[2];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->rearBump;
            } else {
                gPhysScratch *= gCurRacerParams->rearRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = b * gCurRacerBody->rearZ - c * gCurWheel->localX + q;
        gAxleForce.y = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * gAxleForce.y;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
            if (gCurWheel->flags & 0x80000000) {
                if (gCurWheel->compression < 0.0f) {
                    gCurWheel->compression = 0.0f;
                }
                if (gPhysScratch < -3.911111f) {
                    gCurWheel->flags |= 2;
                }
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[3];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->rearBump;
            } else {
                gPhysScratch *= gCurRacerParams->rearRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = b * gCurRacerBody->rearZ - c * gCurWheel->localX + q;
        gAxleForce.y = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * gAxleForce.y;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && gPhysScratch < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

        racer->angle[0] += gPhysicsStep * racer->angVel.x * 6.8356525e8f;
        racer->angle[1] += gPhysicsStep * racer->angVel.y * 6.8356525e8f;
        racer->angle[2] += gPhysicsStep * racer->angVel.z * 6.8356525e8f;
        RacerWrapAngles(racer);
        UpdateOrientation(racer);
        if (racer->groundedWheels & 0xC) {
            b = gPathEdgeA[racer->pathPoint].y + gPathEdgeB[racer->pathPoint].y;
            b -= gPathEdgeA[racer->prevPathPoint].y + gPathEdgeB[racer->prevPathPoint].y;
            gSlopeEulerAngles[0] = AngleAtan2Lerp(b * 0.5f, gCurPath->dist[racer->pathPoint] - gCurPath->dist[racer->prevPathPoint]);
            gSlopeEulerAngles[1] = gCurRacerBody->angle[1];
            gSlopeEulerAngles[2] = 0;
            MtxEuler(gSlopeEulerAngles, gScratchMtx->m);
            e2 = racer->speedBonus * racer->speed * RacerRpmPerSpeed(racer);
            gPathBoostVel.x = e2 * gScratchMtx->m[0][2];
            gPathBoostVel.y = e2 * gScratchMtx->m[1][2];
            gPathBoostSpeed = e2;
            gPathBoostVel.z = e2 * gScratchMtx->m[2][2];
        } else {
            gPathBoostVel.x = 0.0f;
            gPathBoostVel.y = 0.0f;
            gPathBoostVel.z = 0.0f;
            gPathBoostSpeed = 0.0f;
        }
        racer->vel.x += gPathBoostVel.x;
        racer->vel.y += gPathBoostVel.y;
        racer->vel.z += gPathBoostVel.z;
        if (!(count & 1)) {
            res = RacerMoveCollide(racer);
        } else {
            res = RacerMoveCollideTrack(racer);
        }
        if (res != 0) {
            UpdateOrientation(racer);
        }
        racer->vel.x -= gPathBoostVel.x;
        racer->vel.y -= gPathBoostVel.y;
        racer->vel.z -= gPathBoostVel.z;

        /* Spin-out tracking. */
        if (racer->flags & 0x10) {
            gYawDelta = racer->angle[1] - gYawDelta;
            if (gYawDelta < 0.0f && gYawDelta < -2.1474836e9f) {
                gYawDelta += 4294967296.0f;
            }
            if (gYawDelta > 0.0f && gYawDelta > 2.1474836e9f) {
                gYawDelta -= 4294967296.0f;
            }
            gYawDelta *= 8.381903e-8f;
            racer->spinAngle += gYawDelta < 0.0f ? -gYawDelta : gYawDelta;
            if ((gFrameParity != 0) & (count == 1)) {
                gYawDelta = 360.0f - racer->spinAngle;
                while (gYawDelta > 360.0f) {
                    gYawDelta -= 360.0f;
                }
                b = RacerTrackHeadingDiff(racer);
                if ((racer->angVel.y < 0.0f) != (b < 0.0f)) {
                    b = b < 0.0f ? b + 360.0f : 360.0f - b;
                } else {
                    b = b < 0.0f ? -b : b;
                }
                racer->spinAngle += gYawDelta - b;
            }
            if (racer->spinAngle > 270.0f) {
                racer->angVel.y *= 0.99f;
            }
            if (racer->angVel.y < 0.0f ? -racer->angVel.y < 0.04f : racer->angVel.y < 0.04f) {
                if (racer->angVel.y < 0.0f) {
                    racer->angVel.y = -0.04f;
                } else {
                    racer->angVel.y = 0.04f;
                }
            }
            if (racer->spinAngle > 382.5f) {
                racer->spinAngle -= 360.0f;
            }
            if (racer->spinAngle > 348.75f) {
                racer->spinAngle = 0.0f;
                racer->flags &= ~0x10;
                if (racer->angVel.y > 0.048f) {
                    racer->angVel.y = 0.048f;
                } else if (racer->angVel.y < -0.048f) {
                    racer->angVel.y = -0.048f;
                }
                if (racer->flags & 2) {
                    RacerRestoreCameraMode(racer);
                }
            }
        }
        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        w = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + racer->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
        w = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + racer->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
        w = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + racer->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        w = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + racer->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
        w = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + racer->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
        w = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + racer->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
        if (!(count & 1)) {
            if (racer->flags & 0x02000000) {
                RacerUpdateWheelObj(racer);
            }
            WheelFindGround(&racer->wheel[0]);
        } else {
            WheelReprojectPlane((s32 *)racer->wheel); /* walks the four records as words */
        }
        racer->prevGroundedWheels = racer->groundedWheels;
        racer->groundedWheels = 0;
        racer->flags |= 0x10000;

        /* Ground contact. */
        gWheelSink0 = 0.0f;
        gWheelSink1 = 0.0f;
        gWheelSink2 = 0.0f;
        gWheelSink3 = 0.0f;
        c = FloatRecipSafe(gCurRacerMtx->m[1][1]);
        gCurWheel = &racer->wheel[0];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        b = gCurWheel->worldPos.y - q;
        if (b > 0.0f) {
            b *= c; tq = (racer->droopRate * 0.4f + 0.1f) * gCurRacerParams->frontSuspMax;
            if (tq < b) {
                b = tq;
            }
            if (gCurRacerParams->frontSuspMax < gCurWheel->suspLen + b) {
                b = gCurRacerParams->frontSuspMax - gCurWheel->suspLen;
            }
            gCurWheel->suspLen += b;
            gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
            gCurWheel->worldPos.y -= b * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->worldPos.y <= q + 5.344f) {
            b = gCurWheel->worldPos.y - q;
            if (b < 0.0f) {
                gWheelSink0 = -b;
                b = gWheelSink0 * 0.33f * c;
                if (gCurWheel->suspLen - b < gCurRacerParams->frontSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            racer->groundedWheels |= 1;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &racer->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        j = gCurWheel->worldPos.y - q;
        if (j > 0.0f) {
            j *= c; tq = (racer->droopRate * 0.4f + 0.1f) * gCurRacerParams->frontSuspMax;
            if (tq < j) {
                j = tq;
            }
            if (gCurRacerParams->frontSuspMax < gCurWheel->suspLen + j) {
                j = gCurRacerParams->frontSuspMax - gCurWheel->suspLen;
            }
            gCurWheel->suspLen += j;
            gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
            gCurWheel->worldPos.y -= j * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->worldPos.y <= q + 5.344f) {
            j = gCurWheel->worldPos.y - q;
            if (j < 0.0f) {
                gWheelSink1 = -j;
                j = gWheelSink1 * 0.33f * c;
                if (gCurWheel->suspLen - j < gCurRacerParams->frontSuspMin) {
                    j = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= j;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gWheelSink1 -= j * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            racer->groundedWheels |= 2;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &racer->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        b = gCurWheel->worldPos.y - q;
        if (b > 0.0f) {
            b *= c; i2 = (racer->droopRate * 0.4f + 0.1f) * gCurRacerParams->rearSuspMax;
            if (i2 < b) {
                b = i2;
            }
            if (gCurRacerParams->rearSuspMax < gCurWheel->suspLen + b) {
                b = gCurRacerParams->rearSuspMax - gCurWheel->suspLen;
            }
            gCurWheel->suspLen += b;
            gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
            gCurWheel->worldPos.y -= b * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->worldPos.y <= q + 5.344f) {
            b = gCurWheel->worldPos.y - q;
            if (b < 0.0f) {
                gWheelSink2 = -b;
                b = gWheelSink2 * 0.33f * c;
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gWheelSink2 -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            racer->groundedWheels |= 4;
            gCurWheel->flags |= 0x80000000;
        }
        gCurWheel = &racer->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        if (gCurWheel->surfaceFlags & 0x100) {
            racer->flags &= 0xFFFEFFFF;
        }
        q = gCurWheel->groundHeight;
        b = gCurWheel->worldPos.y - q;
        if (b > 0.0f) {
            b *= c; tq = (racer->droopRate * 0.4f + 0.1f) * gCurRacerParams->rearSuspMax;
            if (tq < b) {
                b = tq;
            }
            if (gCurRacerParams->rearSuspMax < gCurWheel->suspLen + b) {
                b = gCurRacerParams->rearSuspMax - gCurWheel->suspLen;
            }
            gCurWheel->suspLen += b;
            gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
            gCurWheel->worldPos.y -= b * gCurRacerMtx->m[1][1];
        }
        if (gCurWheel->worldPos.y <= q + 5.344f) {
            b = gCurWheel->worldPos.y - q;
            if (b < 0.0f) {
                gWheelSink3 = -b;
                b = gWheelSink3 * 0.33f * c;
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gWheelSink3 -= b * gCurRacerMtx->m[1][1];
            }
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            racer->groundedWheels |= 8;
            gCurWheel->flags |= 0x80000000;
        }

        /* Wheels on loose ground (surface flag 2) slow the car on landing. */
        j = 0.0f;
        c = 0.0f;
        for (k = 0; k < 4; k++) {
            gCurWheel = &racer->wheel[k];
            if (gSurfaceLooseFlags[gCurWheel->surface] & 2) {
                j += 1.0f;
                if (!(gCurWheel->flags & 0x80000000)) {
                    c += 1.0f;
                }
            }
        }
        if (racer->groundedWheels != 0) {
            if (!(racer->flags & 0x08000000)) {
                if (j - c > 0.0f) {
                    racer->flags |= 0x08000000;
                    if (racer->airTime >= 11) {
                        j *= 0.1f;
                    } else {
                        j = 0.2f;
                    }
                    if (racer->nitroTimer != 0) {
                        j *= 0.5f;
                    }
                    j = 1.0f - ((1.0f - gCurRacerParams->tyreAdjust) * 0.5f + 0.5f) * j;
                    racer->vel.x *= j;
                    racer->vel.z *= j;
                }
            } else if (j < 1.0f) {
                racer->flags &= 0xF7FFFFFF;
            }
        } else if (j < 1.0f || racer->airTime >= 121) {
            racer->flags &= 0xF7FFFFFF;
        }

        if (racer->groundedWheels != 0) {
            if (racer->prevGroundedWheels == 0 && (racer->angVel.y > 0.06f || racer->angVel.y < -0.06f)) {
                racer->flags |= 0x10;
                racer->grip[0] = 0.0f;
                racer->grip[1] = 0.0f;
                racer->vel.x *= 0.5f;
                racer->vel.z *= 0.5f;
                racer->wheel[0].flags |= 4;
                racer->wheel[1].flags |= 4;
                racer->wheel[2].flags |= 4;
                racer->wheel[3].flags |= 4;
                SoundPlayAtRacer(gSpinOutSound, racer, 0xFF);
            }
            if (racer->airTime >= 11) {
                k = 0;
                if (racer->vel.y < 0.0f) {
                    j = -racer->vel.y * 0.09625668f;
                    k = j + RandSigned();
                    if (k >= 9) {
                        k = 8;
                    } else if (k < 0) {
                        k = 0;
                    }
                }
                n = 0;
                if (k >= 3) {
                    n = racer->wheel[0].surface == 9;
                    n += racer->wheel[1].surface == 9;
                    n += racer->wheel[2].surface == 9;
                    n += racer->wheel[3].surface == 9;
                }
                k2 = 0x3CF;
                if (n < 2) {
                    RacerRumblePulse(racer);
                    k2 = gCrashImpactSounds[k];
                }
                SoundPlayAtRacer(k2, racer, 0xFF);
                j = gAvgWheelNormal.y * 0.8f + (1.0f - gAvgWheelNormal.y);
                c = (1.0f - j) * racer->vel.y;
                if (racer->groundedWheels == 5) {
                    racer->angVel.z -= c * FloatRecipSafe((gCurRacerBody->wheel[1].x + gCurRacerBody->wheel[3].x) * 0.5f);
                } else if (racer->groundedWheels == 0xA) {
                    racer->angVel.z -= c * FloatRecipSafe((gCurRacerBody->wheel[0].x + gCurRacerBody->wheel[2].x) * 0.5f);
                }
                c *= 0.25f;
                if (!(racer->groundedWheels & 0xC)) {
                    racer->angVel.x -= c * FloatRecipSafe(gCurRacerBody->frontZ);
                } else if (!(racer->groundedWheels & 3)) {
                    racer->angVel.x -= c * FloatRecipSafe(gCurRacerBody->rearZ);
                }
                racer->vel.y *= j;
            } else {
                if (racer->airTime >= 5 && (racer->flags & 2)) {
                    SoundPlayAtRacer(gLandThudSounds[RandUpToA(2)], racer, 0xFF);
                }
            }
            if ((racer->groundedWheels == 5) | (racer->groundedWheels == 0xA) || (racer->groundedWheels == 3) | (racer->groundedWheels == 0xC)) {
                racer->twoWheelTime++;
            } else {
                if (racer->airTime == 0 && racer->twoWheelTime >= 5 && (racer->flags & 2)) {
                    SoundPlayAtRacer(gLandThudSounds[RandUpToA(2)], racer, 0xFF);
                }
                racer->twoWheelTime = 0;
            }
            racer->airTime = 0;
            gCurWheel = &racer->wheel[0];
            gCurWheelPair = &racer->wheel[1];
            gAvgWheelNormal.x = gCurWheel->normal.x + gCurWheelPair->normal.x;
            gAvgWheelNormal.y = gCurWheel->normal.y + gCurWheelPair->normal.y;
            gAvgWheelNormal.z = gCurWheel->normal.z + gCurWheelPair->normal.z;
            gCurWheel = &racer->wheel[2];
            gCurWheelPair = &racer->wheel[3];
            gAvgWheelNormal.x += gCurWheel->normal.x + gCurWheelPair->normal.x;
            gAvgWheelNormal.y += gCurWheel->normal.y + gCurWheelPair->normal.y;
            gAvgWheelNormal.z += gCurWheel->normal.z + gCurWheelPair->normal.z;
            gAvgWheelNormal.x *= 0.25f;
            gAvgWheelNormal.y *= 0.25f;
            gAvgWheelNormal.z *= 0.25f;
            k = 0;
            if (gWheelSink0 > 0.0f) {
                k = 1;
            }
            if (gWheelSink1 > 0.0f) {
                k |= 2;
            }
            if (gWheelSink2 > 0.0f) {
                k |= 4;
            }
            if (gWheelSink3 > 0.0f) {
                k |= 8;
            }
            j = 0.0f;
            c = 0.0f;
            switch (k) {
            case 6:
            case 7:
            case 9:
            case 11:
            case 13:
            case 14:
            case 15:
                q = (gWheelSink0 + gWheelSink1 + gWheelSink2 + gWheelSink3) * 0.25f;
                racer->pos.x += q * gAvgWheelNormal.x;
                racer->pos.y += q * gAvgWheelNormal.y;
                racer->pos.z += q * gAvgWheelNormal.z;
                gWheelSink0 -= q;
                gWheelSink1 -= q;
                gWheelSink2 -= q;
                gWheelSink3 -= q;
                j = ((gWheelSink1 + gWheelSink0) * FloatRecipSafe(gCurRacerBody->frontZ) + (gWheelSink3 + gWheelSink2) * FloatRecipSafe(gCurRacerBody->rearZ)) * 0.5f;
                c = ((gWheelSink1 - gWheelSink0) * FloatRecipSafe(racer->wheel[0].localX) + (gWheelSink3 - gWheelSink2) * FloatRecipSafe(racer->wheel[2].localX)) * 0.5f;
                break;
            case 3:
                q = (gWheelSink1 + gWheelSink0) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &racer->wheel[0];
                if (gCurWheel->suspLen - b < gCurRacerParams->frontSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gCurWheel = &racer->wheel[1];
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->suspLen - b < gCurRacerParams->frontSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->frontSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;
                gWheelSink1 -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->rearZ);
                racer->pos.x -= q * gAvgWheelNormal.x;
                racer->pos.y -= q * gAvgWheelNormal.y;
                racer->pos.z -= q * gAvgWheelNormal.z;
                j = (gWheelSink1 + gWheelSink0) * FloatRecipSafe(gCurRacerBody->frontZ) * 0.5f;
                c = (gWheelSink1 - gWheelSink0) * FloatRecipSafe(racer->wheel[0].localX);
                break;
            case 12:
                q = (gWheelSink3 + gWheelSink2) * 0.5f;
                b = q * 0.5f * FloatRecipSafe(gCurRacerMtx->m[1][1]);
                gCurWheel = &racer->wheel[2];
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gCurWheel = &racer->wheel[3];
                gWheelSink0 -= b * gCurRacerMtx->m[1][1];
                if (gCurWheel->suspLen - b < gCurRacerParams->rearSuspMin) {
                    b = gCurWheel->suspLen - gCurRacerParams->rearSuspMin;
                }
                gCurWheel->suspLen -= b;
                gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;
                gWheelSink3 -= b * gCurRacerMtx->m[1][1];
                q -= b * gCurRacerMtx->m[1][1];
                q *= FloatRecipSafe(gCurRacerBody->frontZ);
                racer->pos.x += q * gAvgWheelNormal.x;
                racer->pos.y += q * gAvgWheelNormal.y;
                racer->pos.z += q * gAvgWheelNormal.z;
                j = (gWheelSink3 + gWheelSink2) * FloatRecipSafe(gCurRacerBody->rearZ) * 0.5f;
                c = (gWheelSink3 - gWheelSink2) * FloatRecipSafe(racer->wheel[2].localX);
                break;
            case 5:
                q = (gWheelSink0 + gWheelSink2) * 0.5f * FloatRecipSafe(racer->wheel[3].localX);
                racer->pos.x -= q * gAvgWheelNormal.x;
                racer->pos.y -= q * gAvgWheelNormal.y;
                racer->pos.z -= q * gAvgWheelNormal.z;
                j = gWheelSink0 * FloatRecipSafe(gCurRacerBody->frontZ) + gWheelSink2 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(gWheelSink0 * FloatRecipSafe(racer->wheel[0].localX) + gWheelSink2 * FloatRecipSafe(racer->wheel[2].localX)) * 0.5f;
                break;
            case 10:
                q = (gWheelSink1 + gWheelSink3) * 0.5f * FloatRecipSafe(racer->wheel[2].localX);
                racer->pos.x += q * gAvgWheelNormal.x;
                racer->pos.y += q * gAvgWheelNormal.y;
                racer->pos.z += q * gAvgWheelNormal.z;
                j = gWheelSink1 * FloatRecipSafe(gCurRacerBody->frontZ) + gWheelSink3 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -(gWheelSink1 * FloatRecipSafe(racer->wheel[1].localX) + gWheelSink3 * FloatRecipSafe(racer->wheel[3].localX)) * 0.5f;
                break;
            case 1:
                j = gWheelSink0 * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -gWheelSink0 * FloatRecipSafe(racer->wheel[0].localX);
                break;
            case 2:
                j = gWheelSink1 * FloatRecipSafe(gCurRacerBody->frontZ);
                c = -gWheelSink1 * FloatRecipSafe(racer->wheel[1].localX);
                break;
            case 4:
                j = gWheelSink2 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -gWheelSink2 * FloatRecipSafe(racer->wheel[2].localX);
                break;
            case 8:
                j = gWheelSink3 * FloatRecipSafe(gCurRacerBody->rearZ);
                c = -gWheelSink3 * FloatRecipSafe(racer->wheel[3].localX);
                break;
            }
            j *= 2.2557654e8f;
            c *= 2.2557654e8f;
            if (j > 5.368709e8f) {
                j *= 0.5f;
            }
            racer->angle[0] += j;
            racer->angle[2] += c;
            if (((q != 0.0f) | (j != 0.0f)) || c != 0.0f) {
                gCurRacerBody->angle[0] = MathAngleFromFloat(&racer->angle[0]);
                gCurRacerBody->angle[1] = MathAngleFromFloat(&racer->angle[1]);
                gCurRacerBody->angle[2] = MathAngleFromFloat(&racer->angle[2]);
                MtxEulerTransAndInv(gCurRacerBody->angle, &racer->pos.x, gCurRacerMtx, gCurRacerInvMtx);
                gRacerMtxPtrs[racer->index] = gCurRacerMtx;
                gRacerInvMtxPtrs[racer->index] = gCurRacerInvMtx;
                gCurWheel = &racer->wheel[0];
                gCurWheelPair = &racer->wheel[1];
                w = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + racer->pos.x;
                gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
                gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
                w = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + racer->pos.y;
                gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
                gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
                w = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + racer->pos.z;
                gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->frontY) + w;
                gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + w;
                gCurWheel = &racer->wheel[2];
                gCurWheelPair = &racer->wheel[3];
                w = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + racer->pos.x;
                gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
                gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
                w = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + racer->pos.y;
                gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
                gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
                w = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + racer->pos.z;
                gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->rearY) + w;
                gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + w;
            }
        } else {
            racer->twoWheelTime = 0;
            racer->airTime++;
            racer->flags |= 0x20000;
        }

        /* Speeds in the car frame. */
        racer->forwardSpeed = racer->vel.x * gCurRacerInvMtx->m[2][0] + racer->vel.y * gCurRacerInvMtx->m[2][1] + racer->vel.z * gCurRacerInvMtx->m[2][2];
        racer->sideSpeed = racer->vel.x * gCurRacerInvMtx->m[0][0] + racer->vel.y * gCurRacerInvMtx->m[0][1] + racer->vel.z * gCurRacerInvMtx->m[0][2];
        gPhysSin = AngleSinCos(racer->heading - gCurRacerBody->angle[1], &gPhysCos);
        lat = racer->sideSpeed * gPhysSin + racer->forwardSpeed * gPhysCos;
        if (lat < 0.0f) {
            lat = -lat;
        }
        racer->speed = lat;
        if (racer->groundedWheels != 0) {
            racer->wheelSpeed = lat + gPathBoostSpeed;
        } else if (racer->gear != 0) {
            racer->wheelSpeed = racer->rpm * FloatRecipSafe(gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio) * 0.0017453294f * racer->wheel[2].radius + racer->speedBonus;
        }
        if (racer->speed > 0.7822222f) {
            if (gPhysSin < 0.0f) {
                gUphillFactor -= gPhysSin;
            } else {
                gUphillFactor += gPhysSin;
            }
        }
        if (gUphillFactor > 1.0f) {
            gUphillFactor = 1.0f;
        }
        racer->uphill = racer->uphill * 0.67f + gUphillFactor * 0.33f;
        b = racer->accel.x * gCurRacerInvMtx->m[2][0] + racer->accel.y * gCurRacerInvMtx->m[2][1] + racer->accel.z * gCurRacerInvMtx->m[2][2];
        b += gLongAccelBias;
        racer->longAccel = racer->longAccel * 0.65f + b * 0.35f;
        c = racer->forwardSpeed;
        if (c < 1.0f) {
            if (c > -1.0f) {
                c = 0.0f;
            }
        }
        gCurWheel = &racer->wheel[0];
        j = c * FloatRecipSafe(racer->wheel[0].radius);
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &racer->wheel[1];
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &racer->wheel[2];
        j = c * FloatRecipSafe(racer->wheel[2].radius);
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
        gCurWheel = &racer->wheel[3];
        if (!(gCurWheel->flags & 8) && (gCurWheel->flags & 0xC0000000)) {
            gCurWheel->spin = j;
        }
    }

    /* Skid marks and dust. */
    RacerSyncBody(racer, gCurRacerBody);
    if (gCurRacerBody->flags & gObjFlagActive) {
        if (racer->nitroTimer != 0 && racer->gear > 0 && racer->forwardSpeed > 20.0f) {
            ParticleSpawnRandom(racer, 2);
            ParticleSpawnRandom(racer, 3);
            return;
        }
        fr6 = 0;
        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        count = racer->flags & 0x30;
        k = racer->wheel[0].flags | racer->wheel[1].flags;
        count |= k & 4;
        if ((k & 0x20) && racer->grip[0] < 0.25f) {
            fr6 = 1;
        }
        count |= fr6;
        if (racer->flags & 2) {
            count |= gPrevFrontContacts == 0 && gFrontWheelsDown != 0;
            if (count != 0) {
                ParticleSpawnSurface(racer, 0);
                ParticleSpawnSurface(racer, 1);
            } else if (racer->speed > 1.5644444f) {
                if (gSurfaceLooseFlags[gCurWheel->surface] != 0) {
                    ParticleSpawnSurface(racer, 0);
                }
                if (gSurfaceLooseFlags[gCurWheelPair->surface] != 0) {
                    ParticleSpawnSurface(racer, 1);
                }
            }
        }
        fr7 = 0;
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        k = racer->wheel[2].flags | racer->wheel[3].flags;
        count |= racer->nitroTimer >= 91;
        count |= k & 0x10;
        count |= k & 4;
        if ((k & 0x20) && racer->grip[1] < 0.25f) {
            fr7 = 1;
        }
        count |= fr7;
        count |= gRearWheelsDownPrev == 0 && gRearContacts != 0;
        if (count != 0) {
            ParticleSpawnSurface(racer, 2);
            ParticleSpawnSurface(racer, 3);
        } else if (racer->speed > 1.5644444f) {
            if (gSurfaceLooseFlags[gCurWheel->surface] != 0) {
                ParticleSpawnSurface(racer, 2);
            }
            if (gSurfaceLooseFlags[gCurWheelPair->surface] != 0) {
                ParticleSpawnSurface(racer, 3);
            }
        }
    }
}

/* Racer physics sub-step loop (9,056 bytes): gPhysicsSubsteps sub-steps of engine,
 * wheel spin, suspension, integration, orientation and ground contact.
 * Notes (passes 29-31):
 * - The orientation matrices are a struct (MtxF34 { float m[3][4]; }): its
 *   loads are MEM_IN_STRUCT, so sched does not order them after the
 *   address-taken k/hit stack stores.
 * - The contact offset is a RacerVec3 *; per-gear ratios are an array of
 *   one-float structs (gearRatio[i - 1] gives retail's base + index addu).
 * - Variables shared as in retail: a = cube, throttle, gear factor, spin and
 *   angvel[0]; d = gap/target/fraction; w = suspension sum and ground height.
 * - Loop head: t = steer * params->steerRange is computed right after the angle copy
 *   and stored to steerAngle after the table lookups. Its loads then come early
 *   in the RTL, so sched1 places them before the second groundedWheels load (retail's
 *   v1 reuse for gCurRacerParams and that load), and the multiply's first operand
 *   is steer. Writing the steerAngle statement between the lookups instead
 *   lengthens the gBitCount2 address pseudo's life past loop.c's threshold,
 *   which hoists it into a register. */

/* Racer physics: gPhysicsSubsteps sub-steps of engine, wheel spin, suspension,
   integration, orientation and ground contact. */
void RacerCrashPhysics(Racer *racer)
{
    s32 hit;
    s32 k;
    s32 count;
    float a;
    float b;
    float d;
    float e;
    float g;
    float h;
    float t;
    float w;
    RacerVec3 *p;

    count = gPhysicsSubsteps;
    gCurRacerParams = racer->params;
    gCurRacerBody = racer->body;
    gCurRacerMtx = &gRacerMatrices[racer->index];
    gCurRacerInvMtx = &gRacerInvMtx[racer->index];
    for (; count > 0; count--) {
        gCrashAngleDelta = racer->angle[0];
        t = racer->steer * gCurRacerParams->steerRange;
        gPrevFrontContacts = gBitCount2[racer->prevGroundedWheels & 3];
        gRearWheelsDownPrev = gBitCount2[(racer->prevGroundedWheels >> 2) & 3];
        gPrevContacts = gPrevFrontContacts + gRearWheelsDownPrev;
        gFrontWheelsDown = gBitCount2[racer->groundedWheels & 3];
        gRearContacts = gBitCount2[(racer->groundedWheels >> 2) & 3];
        racer->steerAngle = t;
        gWheelsDown = gFrontWheelsDown + gRearContacts;
        if (gWheelsDown != 0) {
            gInvContacts = gReciprocals[gWheelsDown];
            gInvFrontContacts = gReciprocals[gFrontWheelsDown];
            gRearWheelsDownRecip = gReciprocals[gRearContacts];
        } else {
            gInvContacts = gFltMaxCrash;
            gInvFrontContacts = gFltMaxCrash;
            gRearWheelsDownRecip = gFltMaxCrash;
        }
        if (racer->brake >= 0.05f) {
            a = racer->brake * racer->brake;
            a *= racer->brake;
            gCrashFrontBrake = a * 5500.0f;
            gCrashRearBrake = gCrashFrontBrake;
        } else {
            gCrashFrontBrake = 0.0f;
            gCrashRearBrake = 0.0f;
        }
        gCurWheel = &racer->wheel[2];
        if (racer->gear > 0) {
            gCrashWheelRpm = racer->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gCrashWheelRpm *= gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio;
            if (gCrashWheelRpm < 0.0f) {
                gCrashWheelRpm = -gCrashWheelRpm;
            }
        } else if (racer->gear == -1) {
            gCrashWheelRpm = racer->forwardSpeed * FloatRecipSafe(gCurWheel->radius) * 572.95776f;
            gCrashWheelRpm *= gCurRacerParams->gearRatio[0] * -1.5f * racer->driveRatio;
            if (gCrashWheelRpm < 0.0f) {
                gCrashWheelRpm = -gCrashWheelRpm;
            }
        } else {
            gCrashWheelRpm = racer->throttle * 8000.0f;
        }
        a = racer->throttle * 8000.0f;
        racer->wheelRpm = racer->wheelRpm * 0.75f + gCrashWheelRpm * 0.25f;
        gCrashWheelRpm = racer->wheelRpm;
        d = a - gCrashWheelRpm;
        if (racer->gear == 1) {
            if ((gCrashWheelRpm < 2500.0f) & (d > 0.0f)) {
                if (d < 2000.0f) {
                    d = a;
                } else {
                    d = gCrashWheelRpm + 2000.0f;
                }
            } else if ((gCrashWheelRpm < 4500.0f) & (d > 0.0f)) {
                if (gCrashWheelRpm + d < 4500.0f) {
                    d = a;
                } else {
                    d = 4500.0f;
                }
            } else {
                d = gCrashWheelRpm;
            }
            if (d > 8000.0f) {
                d = 8000.0f;
            }
        } else {
            d = gCrashWheelRpm;
            if (d < 750.0f) {
                d = 750.0f;
            }
        }
        g = d * 0.002f;
        k = g;
        d = g - k;
        if (racer->gear > 0) {
            e = gEngineTorqueCurve[k] * (1.0f - d) + gEngineTorqueCurve[k + 1] * d;
            racer->flags &= ~0x400;
            gCrashEngineTorque = gCurRacerParams->engineTorque * e;
            if (racer->throttle < 0.05f) {
                gCrashEngineTorque *= 0.0f;
            }
            a = gGearTorqueScale[racer->gear] * gCurRacerParams->gearRatio[racer->gear - 1];
            gCrashDriveTorque = racer->torqueScale * gCrashEngineTorque * a;
            if (racer->flags & 0x2000) {
                gCrashWheelRpm = 750.0f;
                racer->rpm -= 1000.0f;
            }
        } else {
            gCrashDriveTorque = 0.0f;
        }
        if (gCurWheel->flags & 0x10) {
            if (gRearContacts != 0) {
                gCrashWheelRpm = 100.0f;
            } else {
                gCrashWheelRpm = 200.0f;
            }
        } else if (gCurWheel->flags & 0x20) {
            if (gRearContacts != 0) {
                gCrashWheelRpm = -100.0f;
            } else {
                gCrashWheelRpm = -200.0f;
            }
        } else {
            if (gCrashWheelRpm < 750.0f) {
                gCrashWheelRpm = racer->throttle * 8000.0f;
            }
            gCrashWheelRpm = (gCrashWheelRpm - racer->rpm) * 0.125f;
        }
        racer->rpm += gCrashWheelRpm;
        if (racer->rpm > 8000.0f) {
            racer->rpm = 8000.0f;
        } else if (racer->rpm < gIdleRpm) {
            racer->rpm = gIdleRpm;
        }
        racer->latAccel *= 0.4f;
        if (racer->vel.y < 0.0f && racer->airTime >= 5 && racer->vel.y < -273.77777f) {
            racer->vel.y = -273.77777f;
        }
        if (racer->flags & 0x1000) {
            racer->flags &= ~0x1000;
        }

        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (racer->grip[0] >= 0.95f) {
            racer->grip[0] = 1.0f;
        } else {
            racer->grip[0] = racer->grip[0] * 0.98f + (1.0f - 0.98f);
            if (racer->grip[0] > 1.0f) {
                racer->grip[0] = 1.0f;
            }
        }
        gCurWheel->spin *= 0.98f;
        gCurWheelPair->spin *= 0.98f;
        b = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
        a = gCrashFrontBrake * gCurRacerParams->frontTorqueSplit * 0.5f;
        if (b < 0.0f) {
            a = -a;
        } else if (b == 0.0f) {
            a = 0.0f;
        }
        if (a < 0.0f) {
            if (a < b) {
                a = b;
            }
        } else if (a > 0.0f) {
            if (b < a) {
                a = b;
            }
        }
        gCurWheel->spin -= a * 0.3f;
        gCurWheelPair->spin = gCurWheel->spin;

        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        gCurWheel->flags &= ~0x3C;
        gCurWheelPair->flags &= ~0x3C;
        if (racer->grip[1] >= 0.95f) {
            racer->grip[1] = 1.0f;
        } else {
            racer->grip[1] = racer->grip[1] * 0.98f + (1.0f - 0.98f);
            if (racer->grip[1] > 1.0f) {
                racer->grip[1] = 1.0f;
            }
        }
        gCurWheel->spin *= 0.98f;
        gCurWheelPair->spin *= 0.98f;
        if (gCrashDriveTorque >= gCrashRearBrake) {
            if (gCrashDriveTorque > 0.0f) {
                gCurWheel->flags |= 0x10;
                gCurWheelPair->flags |= 0x10;
            }
            a = (gCrashDriveTorque - gCrashRearBrake) * gCurRacerParams->rearTorqueSplit * 0.5f;
        } else {
            gCurWheel->flags |= 0x20;
            gCurWheelPair->flags |= 0x20;
            b = (gCurWheel->spin + gCurWheelPair->spin) * 0.5f;
            a = (gCrashRearBrake - gCrashDriveTorque) * gCurRacerParams->rearTorqueSplit * 0.5f;
            if (b < 0.0f) {
                a = -a;
            } else if (b == 0.0f) {
                a = 0.0f;
            }
            if (a < 0.0f) {
                if (a < b) {
                    a = b;
                }
            } else if (a > 0.0f) {
                if (b < a) {
                    a = b;
                }
            }
            a = -a;
        }
        gCurWheel->spin += a * 0.3f;
        gCurWheelPair->spin = gCurWheel->spin;

        racer->accel.x = 0.0f;
        racer->accel.y = -0.82500005f;
        racer->accel.z = 0.0f;
        racer->vel.x += gPhysicsStep * racer->accel.x;
        racer->vel.y += gPhysicsStep * racer->accel.y;
        racer->vel.z += gPhysicsStep * racer->accel.z;
        a = racer->angVel.x;
        d = racer->angVel.z;
        w = racer->vel.x * gCurRacerInvMtx->m[1][0] + racer->vel.y * gCurRacerInvMtx->m[1][1] + racer->vel.z * gCurRacerInvMtx->m[1][2];

        gCurWheel = &racer->wheel[0];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->frontBump;
            } else {
                gPhysScratch *= gCurRacerParams->frontRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = a * gCurRacerBody->frontZ - d * gCurWheel->localX + w;
        h = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * h;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && gPhysScratch < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[1];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->frontSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->frontMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->frontBump;
            } else {
                gPhysScratch *= gCurRacerParams->frontRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = a * gCurRacerBody->frontZ - d * gCurWheel->localX + w;
        h = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * h;
        if (gCurWheel->suspLen < gCurRacerParams->frontSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMin;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && gPhysScratch < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->frontSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->frontSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->frontMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[2];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->rearBump;
            } else {
                gPhysScratch *= gCurRacerParams->rearRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = a * gCurRacerBody->rearZ - d * gCurWheel->localX + w;
        h = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * h;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
            if (gCurWheel->flags & 0x80000000) {
                if (gCurWheel->compression < 0.0f) {
                    gCurWheel->compression = 0.0f;
                }
                if (gPhysScratch < -3.911111f) {
                    gCurWheel->flags |= 2;
                }
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

        gCurWheel = &racer->wheel[3];
        gCurWheel->flags &= ~2;
        if (!(gCurWheel->flags & 0x80000000)) {
            gPhysScratch = gCurWheel->suspLen * gCurRacerParams->rearSpring;
            gPhysScratch = gPhysScratch * FloatRecipSafe(gCurRacerParams->rearMass) - gCurRacerInvMtx->m[1][1] * 1.1f;
            if (gPhysScratch > 0.0f) {
                gPhysScratch *= gCurRacerParams->rearBump;
            } else {
                gPhysScratch *= gCurRacerParams->rearRebound;
            }
            gCurWheel->compression += gPhysScratch;
        }
        gPhysScratch = a * gCurRacerBody->rearZ - d * gCurWheel->localX + w;
        h = gPhysScratch - gCurWheel->compression;
        gCurWheel->compression = gPhysScratch;
        if (gCurWheel->compression > 0.0f) {
            gCurWheel->compression *= gCurRacerParams->frontBump;
        } else {
            gCurWheel->compression *= gCurRacerParams->frontRebound;
        }
        if (gCurWheel->suspLen <= gCurRacerParams->frontSuspMin) {
            gPhysScratch = 0.0f;
        }
        gCurWheel->suspLen += gPhysicsStep * 0.25f * h;
        if (gCurWheel->suspLen < gCurRacerParams->rearSuspMin) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMin;
            if (gCurWheel->compression < 0.0f) {
                gCurWheel->compression = 0.0f;
            }
            if ((gCurWheel->flags & 0x80000000) && gPhysScratch < -3.911111f) {
                gCurWheel->flags |= 2;
            }
        }
        if (gCurWheel->suspLen > gCurRacerParams->rearSuspMax) {
            gCurWheel->suspLen = gCurRacerParams->rearSuspMax;
            if (gCurWheel->compression > 0.0f) {
                gCurWheel->compression = 0.0f;
            }
        }
        gCurWheel->localY = gCurRacerParams->rearMountY - gCurWheel->suspLen;

        racer->angle[0] += gPhysicsStep * racer->angVel.x * 2.1474836e9f * 0.31830987f;
        racer->angle[1] += gPhysicsStep * racer->angVel.y * 2.1474836e9f * 0.31830987f;
        racer->angle[2] += gPhysicsStep * racer->angVel.z * 2.1474836e9f * 0.31830987f;
        if (racer->angle[0] < -2.1474836e9f) {
            racer->angle[0] += 4294967296.0f;
        }
        if (racer->angle[0] >= 2.1474836e9f) {
            racer->angle[0] -= 4294967296.0f;
        }
        if (racer->angle[1] < -2.1474836e9f) {
            racer->angle[1] += 4294967296.0f;
        }
        if (racer->angle[1] >= 2.1474836e9f) {
            racer->angle[1] -= 4294967296.0f;
        }
        if (racer->angle[2] < -2.1474836e9f) {
            racer->angle[2] += 4294967296.0f;
        }
        if (racer->angle[2] >= 2.1474836e9f) {
            racer->angle[2] -= 4294967296.0f;
        }
        UpdateOrientation(racer);
        gCrashAngleDelta = racer->angle[0] - gCrashAngleDelta;
        if (gCrashAngleDelta < 0.0f && gCrashAngleDelta < -2.1474836e9f) {
            gCrashAngleDelta += 4294967296.0f;
        }
        if (gCrashAngleDelta > 0.0f && gCrashAngleDelta > 2.1474836e9f) {
            gCrashAngleDelta -= 4294967296.0f;
        }
        gCrashAngleDelta *= 8.381903e-8f;
        racer->spinAngle += gCrashAngleDelta < 0.0f ? -gCrashAngleDelta : gCrashAngleDelta;
        if (racer->spinAngle > 315.0f) {
            racer->angVel.x *= 0.95f;
            racer->angVel.z *= 0.95f;
        }
        if (racer->spinAngle > 337.5f) {
        crash:
            racer->flags &= ~0x20;
            racer->spinAngle = 0.0f;
            racer->physicsFunc = RacerPhysicsDrive;
            if (racer->flags & 2) {
                RacerRestoreCameraMode(racer);
            }
            break;
        }
        if (RacerMoveCollideTrack(racer) != 0) {
            UpdateOrientation(racer);
        }

        gCurWheel = &racer->wheel[0];
        gCurWheelPair = &racer->wheel[1];
        b = gCurRacerMtx->m[0][2] * gCurRacerBody->frontZ + racer->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->frontY) + b;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + b;
        b = gCurRacerMtx->m[1][2] * gCurRacerBody->frontZ + racer->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->frontY) + b;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + b;
        b = gCurRacerMtx->m[2][2] * gCurRacerBody->frontZ + racer->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->frontY) + b;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->frontY) + b;
        gCurWheel = &racer->wheel[2];
        gCurWheelPair = &racer->wheel[3];
        b = gCurRacerMtx->m[0][2] * gCurRacerBody->rearZ + racer->pos.x;
        gCurWheel->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheel->localX + gCurRacerMtx->m[0][1] * (gCurWheel->localY - gCurRacerBody->rearY) + b;
        gCurWheelPair->worldPos.x = gCurRacerMtx->m[0][0] * gCurWheelPair->localX + gCurRacerMtx->m[0][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + b;
        b = gCurRacerMtx->m[1][2] * gCurRacerBody->rearZ + racer->pos.y;
        gCurWheel->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheel->localX + gCurRacerMtx->m[1][1] * (gCurWheel->localY - gCurRacerBody->rearY) + b;
        gCurWheelPair->worldPos.y = gCurRacerMtx->m[1][0] * gCurWheelPair->localX + gCurRacerMtx->m[1][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + b;
        b = gCurRacerMtx->m[2][2] * gCurRacerBody->rearZ + racer->pos.z;
        gCurWheel->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheel->localX + gCurRacerMtx->m[2][1] * (gCurWheel->localY - gCurRacerBody->rearY) + b;
        gCurWheelPair->worldPos.z = gCurRacerMtx->m[2][0] * gCurWheelPair->localX + gCurRacerMtx->m[2][1] * (gCurWheelPair->localY - gCurRacerBody->rearY) + b;
        if (!(count & 1)) {
            if (racer->flags & 0x02000000) {
                RacerDetachWheelObj(racer);
            }
            WheelFindGround(&racer->wheel[0]);
        } else {
            WheelReprojectPlane((s32 *)racer->wheel); /* walks the four records as words */
        }

        if (racer->vel.y < 0.0f) {
            gCurWheel = &racer->wheel[0];
            gCurWheelPair = &racer->wheel[1];
            gAvgWheelNormal.x = gCurWheel->normal.x + gCurWheelPair->normal.x;
            gAvgWheelNormal.y = gCurWheel->normal.y + gCurWheelPair->normal.y;
            gAvgWheelNormal.z = gCurWheel->normal.z + gCurWheelPair->normal.z;
            gCurWheel = &racer->wheel[2];
            gCurWheelPair = &racer->wheel[3];
            gAvgWheelNormal.x += gCurWheel->normal.x + gCurWheelPair->normal.x;
            gAvgWheelNormal.y += gCurWheel->normal.y + gCurWheelPair->normal.y;
            gAvgWheelNormal.z += gCurWheel->normal.z + gCurWheelPair->normal.z;
            gAvgWheelNormal.x *= 0.25f;
            gAvgWheelNormal.y *= 0.25f;
            gAvgWheelNormal.z *= 0.25f;
            p = BoxLowestCorner(gCurRacerBody->model, gCurRacerMtx);
            w = p->y + racer->pos.y;
            hit = 0;
            k = -1;
            if (w < CollGroundHeight(p->x + racer->pos.x, p->z + racer->pos.z, &racer->section, &gRacerGroundNormal, (TrackItem **)&hit, &k)) /* hit is a word local */ {
                if (racer->vel.y < 0.0f) {
                    a = -racer->vel.y * 0.09625668f;
                    k = a + RandSigned() + 2.0f;
                    if (k >= 9) {
                        k = 8;
                    } else if (k < 0) {
                        k = 0;
                    }
                } else {
                    k = 0;
                }
                SoundPlayAtRacer(gCrashImpactSounds[k], racer, 0xFF);
                if (gAvgWheelNormal.x * gCurRacerMtx->m[0][1] + gAvgWheelNormal.y * gCurRacerMtx->m[1][1] + gAvgWheelNormal.z * gCurRacerMtx->m[2][1] > 0.0f) {
                    goto crash; /* retail has one copy of the crash block (a copy here does not match) */
                }
                if (!(gTrackSections[racer->section].flags & 2)) {
                    racer->vel.y = 24.750002f;
                } else {
                    racer->vel.y = 16.5f;
                }
                racer->vel.x = 0.0f;
                racer->vel.z = 0.0f;
                RacerStartRoll(racer, 1, 1);
                racer->airTime = 0;
            }
        }

        racer->airTime++;
        gCurWheel = &racer->wheel[0];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gCurWheel = &racer->wheel[1];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gCurWheel = &racer->wheel[2];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        gCurWheel = &racer->wheel[3];
        k = (gCurWheel->flags & 0x80000000) >> 1;
        gCurWheel->flags = (gCurWheel->flags & 0x3FFFFFFF) | k;
        racer->prevGroundedWheels = racer->groundedWheels;
        racer->groundedWheels = 0;
        racer->forwardSpeed = racer->vel.x * gCurRacerInvMtx->m[2][0] + racer->vel.y * gCurRacerInvMtx->m[2][1] + racer->vel.z * gCurRacerInvMtx->m[2][2];
        racer->sideSpeed = racer->vel.x * gCurRacerInvMtx->m[0][0] + racer->vel.y * gCurRacerInvMtx->m[0][1] + racer->vel.z * gCurRacerInvMtx->m[0][2];
        gPhysSin = AngleSinCos(racer->heading, &gPhysCos);
        racer->speed = racer->vel.x * gPhysSin + racer->vel.z * gPhysCos;
        if (racer->gear != 0) {
            racer->wheelSpeed = racer->rpm * FloatRecipSafe(gCurRacerParams->gearRatio[racer->gear - 1] * racer->driveRatio) * 0.0017453294f * racer->wheel[2].radius;
        } else {
            racer->wheelSpeed = sqrtf(racer->vel.x * racer->vel.x + racer->vel.z * racer->vel.z);
        }
        racer->uphill *= 0.67f;
    }
    RacerSyncBody(racer, gCurRacerBody);
}

/* Wrap *value into (-2^32, 2^32) (reset beyond +-2^33), then return it as an
   even integer, or -1 when half of it exceeds 2^31. */
s32 MathAngleFromFloat(float *value)
{
    float raw = *value;
    float half;

    if (raw > 8589934592.0f) {
        *value = 0.0f;
    } else if (raw < -8589934592.0f) {
        *value = 0.0f;
    } else if (raw > 4294967296.0f) {
        *value = raw - 4294967296.0f;
    } else if (raw < -4294967296.0f) {
        *value = raw + 4294967296.0f;
    }
    half = *value / 2.0f;
    if (half > 2147483648.0f) {
        return -1;
    }
    return (s32)half * 2;
}
