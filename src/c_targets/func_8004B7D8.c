/* kmc-flags: -g */
/* Thread that throws an object with a random speed and spin, lets it fall
   onto the collision grid and respawns it at its home triangle. The scratch
   float f is address-taken (sp+0x18); spin[0] is stored before f is set from
   it, n carries the tri test and the walk counter, gCollHitCellIndex is read as an
   array element and the bounce factor through a pointer, which keeps the
   retail order of those loads against the stores before them. */
#include "offroad_collision.h"
#include "offroad_object.h"

extern s32 MathAngleFromFloat(float *);
extern s32 RaceAnyPlayerBetween(s32, s32);
extern float CollGroundHeightSkip(float, float, s32 *, void *, TrackItem **, s32 *);
extern s32 ObjFindTaggedInList(TrackItem *, s32, s32, s32);
extern float AngleCos(s32);
extern float AngleSin(s32);
extern void TaskWait(s32, s32);
extern float RandSigned(void);
extern float *ObjBoxLowestCorner(SceneObject *);
extern float gGravity;
extern s32 *gSectionObjCounts;
extern s32 gCollHitCellIndex[];
extern s32 gFrameTicks;
extern TrackSection *gTrackSections;
extern ObjHopCtx *gCurrentTask;

extern RacerVec3 gObjLowCorner;
extern s32 gObjGroundNormal;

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

    self = gCurrentTask;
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
                obj->slot = ObjFindTaggedInList(self->tri, gCollHitCellIndex[0], self->cell, obj->slot);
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
