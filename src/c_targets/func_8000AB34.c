/* The header reads the six section counts through one walking pointer and
 * computes prop from it before the total is read in place (`left = *cursor -
 * left`), which is how retail allocates and schedules them. gCollVelDelta/C4 are
 * one struct global (stores through racer alias them), the task selection calls
 * TaskCreateRaw in both arms, and the tag is written lap | 0x8000 | left << 24. */
/* kmc-flags: -g */
#include "offroad_collision.h"
#include "offroad_object.h"

extern s32 *gCollSectionProps;
extern u32 gPropKnockedBits[];
extern float gCollRadiusSq;
extern SceneModel *gCollBounds;
extern float gCollYawCos;
extern float gCollYawSin;
extern RacerVec3 gCollPoints[4];
extern RacerVec3 gCollVelDelta; /* push-back velocity */
extern float gCollTmp4, gCollTmp5;
extern float gCollTmp6, gCollTmp7, gCollTmp8, gCollTmp9;
extern float gCollTmp10, gCollTmp11, gCollTmp12, gCollTmp13;
extern float gCollTmp14, gCollTmp15;
extern float gCollTmp16, gCollTmp17, gCollTmp18, gCollTmp19;
extern s32 gCollSection;
extern s32 gNumPlayers;
extern s32 gTrackSectionCount;
extern s32 gWindowBackEndId[];
extern s32 gWindowBackCount[];
extern s32 gWindowAheadCount[];
extern SceneObject *gPropObjList;
extern u32 gObjFlagHasTask;
extern u32 gLow16Mask;
extern s32 gPropHitSounds[];
extern s32 gCollObj;
extern float FloatRecipSafe(float);
extern PropFallCtx *TaskCreateRaw(void (*)(void), u32);
extern void PropFallAngledTask(void);
extern void PropFallTask(void);
extern void PropMarkKnocked(u32, u32);
extern void RumbleRacerShort(Racer *);
extern s32 SoundPlayAtPlayerBody(s32, s32, s32);

/* Test the racer at `pos` against the track props: a prop whose collision
   bit is clear, within reach and not below the car, inside the car's
   footprint (the rotated bounds corners split into two triangles) is hit.
   A hit pushes the racer back, starts the prop's sound task (or marks the
   prop) and plays the prop's crash sound for the player. Returns 4 on a
   hit, else 0. */
s32 RacerCollideLooseProps(Racer *racer, RacerVec3 *pos)
{
    s32 *cursor;
    TrackItem *prop;
    SceneModel *model;
    SceneObject *pobj;
    PropFallCtx *task;
    s32 result;
    s32 ready;
    s32 n1;
    s32 n2;
    s32 n3;
    s32 count;
    s32 left;
    s32 id;
    s32 j;
    s32 sectionGap;
    u32 tag;
    float dx;
    float dz;
    float pushScale;

    result = 0;
    ready = 0;
    cursor = gCollSectionProps;
    left = *cursor++;
    n1 = *cursor++;
    n2 = *cursor++;
    n3 = *cursor++;
    count = *cursor++;
    cursor++;
    prop = (TrackItem *)(cursor + 1);
    left += n1;
    left += n2;
    left += n3;
    prop += left;
    left = *cursor - left;
    for (count--; count != -1; prop++, count--) {
        if (prop->flags & 0x04000000) {
            model = ((SceneModel **)prop->model)[2];
        } else {
            model = prop->model;
        }
        id = (s16)(prop->kind >> 16);
        left--;
        if (gPropKnockedBits[(u32)id >> 5] & (1 << (id & 0x1F))) {
            continue;
        }
        dz = prop->pos.z - pos->z;
        dx = prop->pos.x - pos->x;
        if (dz * dz + dx * dx >= gCollRadiusSq) {
            continue;
        }
        if (prop->pos.y + model->max.y < pos->y) {
            continue;
        }
        if (!ready) {
            gCollPoints[0].x = gCollBounds->min.x * 1.25f * gCollYawCos + gCollBounds->max.z * 1.1f * gCollYawSin;
            gCollPoints[0].z = gCollBounds->min.x * 1.25f * -gCollYawSin + gCollBounds->max.z * 1.1f * gCollYawCos;
            gCollPoints[1].x = gCollBounds->max.x * 1.25f * gCollYawCos + gCollBounds->max.z * 1.1f * gCollYawSin;
            gCollPoints[1].z = gCollBounds->max.x * 1.25f * -gCollYawSin + gCollBounds->max.z * 1.1f * gCollYawCos;
            gCollPoints[2].x = gCollBounds->max.x * 1.25f * gCollYawCos + gCollBounds->min.z * 1.1f * gCollYawSin;
            gCollPoints[2].z = gCollBounds->max.x * 1.25f * -gCollYawSin + gCollBounds->min.z * 1.1f * gCollYawCos;
            gCollPoints[3].x = gCollBounds->min.x * 1.25f * gCollYawCos + gCollBounds->min.z * 1.1f * gCollYawSin;
            gCollPoints[3].z = gCollBounds->min.x * 1.25f * -gCollYawSin + gCollBounds->min.z * 1.1f * gCollYawCos;
            gCollTmp6 = gCollPoints[1].x - gCollPoints[0].x;
            gCollTmp7 = gCollPoints[1].z - gCollPoints[0].z;
            ready = 1;
            gCollTmp8 = gCollPoints[3].x - gCollPoints[0].x;
            gCollTmp9 = gCollPoints[3].z - gCollPoints[0].z;
            if (gCollTmp6 != 0.0f) {
                gCollTmp17 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
            } else {
                gCollTmp17 = FloatRecipSafe(gCollTmp8);
            }
            if (gCollTmp8 == 0.0f) {
                gCollTmp16 = FloatRecipSafe(gCollTmp6);
            } else {
                gCollTmp16 = FloatRecipSafe(gCollTmp9 * gCollTmp6 - gCollTmp8 * gCollTmp7);
            }
            gCollTmp10 = gCollPoints[3].x - gCollPoints[2].x;
            gCollTmp11 = gCollPoints[3].z - gCollPoints[2].z;
            gCollTmp12 = gCollPoints[1].x - gCollPoints[2].x;
            gCollTmp13 = gCollPoints[1].z - gCollPoints[2].z;
            if (gCollTmp10 != 0.0f) {
                gCollTmp19 = FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
            } else {
                gCollTmp19 = FloatRecipSafe(gCollTmp12);
            }
            if (gCollTmp12 == 0.0f) {
                gCollTmp18 = FloatRecipSafe(gCollTmp10);
            } else {
                gCollTmp18 = FloatRecipSafe(gCollTmp13 * gCollTmp10 - gCollTmp12 * gCollTmp11);
            }
        }
        gCollTmp4 = dx - gCollPoints[0].x;
        gCollTmp5 = dz - gCollPoints[0].z;
        if (gCollTmp6 == 0.0f) {
            gCollTmp15 = gCollTmp4 * gCollTmp17;
        } else {
            gCollTmp15 = (gCollTmp5 * gCollTmp6 - gCollTmp4 * gCollTmp7) * gCollTmp17;
        }
        if (gCollTmp8 == 0.0f) {
            gCollTmp14 = gCollTmp4 * gCollTmp16;
        } else {
            gCollTmp14 = (gCollTmp9 * gCollTmp4 - gCollTmp8 * gCollTmp5) * gCollTmp16;
        }
        if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
            gCollTmp4 = dx - gCollPoints[2].x;
            gCollTmp5 = dz - gCollPoints[2].z;
            if (gCollTmp10 == 0.0f) {
                gCollTmp15 = gCollTmp4 * gCollTmp19;
            } else {
                gCollTmp15 = (gCollTmp5 * gCollTmp10 - gCollTmp4 * gCollTmp11) * gCollTmp19;
            }
            if (gCollTmp12 == 0.0f) {
                gCollTmp14 = gCollTmp4 * gCollTmp18;
            } else {
                gCollTmp14 = (gCollTmp13 * gCollTmp4 - gCollTmp12 * gCollTmp5) * gCollTmp18;
            }
            if (gCollTmp15 < 0.0f || gCollTmp14 < 0.0f || gCollTmp15 > 1.0f || gCollTmp14 > 1.0f) {
                continue;
            }
        }
        pushScale = (2.25f - racer->params->bumpWeight) * -0.15f;
        result = 4;
        gCollTmp14 = pushScale;
        if (racer->helmetValue != 0) {
            gCollTmp14 = pushScale * 0.5f;
        }
        gCollVelDelta.x = racer->vel.x * gCollTmp14;
        gCollVelDelta.z = racer->vel.z * gCollTmp14;
        racer->vel.x += gCollVelDelta.x;
        racer->vel.z += gCollVelDelta.z;
        tag = (gCollSection << 16) | 0x8000 | (left << 24);
        left = 0;
        racer->accel.x = gCollVelDelta.x;
        racer->accel.z = gCollVelDelta.z;
        for (j = 0; j < gNumPlayers; j++) {
            sectionGap = gCollSection - gWindowBackEndId[j];
            sectionGap = (sectionGap < 0) ? sectionGap + gTrackSectionCount : sectionGap;
            if (gWindowAheadCount[j] + gWindowBackCount[j] >= sectionGap) {
                left = j + 1;
                break;
            }
        }
        if (left != 0) {
            for (pobj = gPropObjList; pobj != 0; pobj = pobj->listNext) {
                if (pobj->tag == tag) {
                    break;
                }
            }
            if (pobj != 0) {
                if (pobj->flags & 4) {
                    task = TaskCreateRaw(PropFallTask, 0x2800);
                } else {
                    task = TaskCreateRaw(PropFallAngledTask, 0x2800);
                }
                if (task != 0) {
                    gPropKnockedBits[(u32)id >> 5] |= 1 << (id & 0x1F);
                    task->obj = pobj;
                    task->u18.angle = racer->heading;
                    pobj->task = (struct SceneTask *)task;
                    pobj->flags |= gObjFlagHasTask;
                } else {
                    PropMarkKnocked(prop->kind, racer->heading);
                }
                if (racer->flags & 2) {
                    id = pobj->kind & gLow16Mask;
                    if ((u32)id < 13) {
                        RumbleRacerShort(racer);
                        SoundPlayAtPlayerBody(gPropHitSounds[id], gCollObj, 0xFF);
                    }
                }
                continue;
            }
        }
        PropMarkKnocked(prop->kind, racer->heading);
    }
    return result;
}
