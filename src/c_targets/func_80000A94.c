/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u32 flags;
    u8 unk4[0x3C - 0x4];
    s32 prev;
    s32 index;
    u8 unk44[0x50 - 0x44];
    s32 base;
    s32 progress;
    u8 unk58[0x68 - 0x58];
    s32 unk68;
    u8 unk6C[0x70 - 0x6C];
    float x;
    float unk74;
    float z;
    Vec3f vel;
    u8 unk88[0x98 - 0x88];
    float heading;
} Racer;

typedef struct {
    u8 unk0[0x3C];
    s32 *table;
    s32 base;
} Course;

extern s32 D_80087FC0;
extern s32 D_80087FC4;
extern float D_80087FC8;
extern Vec3f D_80087FCC;
extern Vec3f D_80087FD8;
extern Vec3f *gPathEdgeB;
extern Vec3f *gPathEdgeA;
extern s32 D_80096A8C;
extern s32 D_80102284;
extern Course *gCurPath;
extern float VecDotXZ(Vec3f *, Vec3f *);
extern void RacerCheckOvertake(Racer *);
extern void PathStepPoint(Racer *);
extern s32 MathAngleFromFloat(float *);
extern s32 RacerCountLap(Racer *);
extern void RacerFinish(Racer *);
extern float AngleSinCosLerp(s32, float *);
extern s32 AngleAtan2Lerp(float, float);

/* Track the racer against path points D_80087FC4 (current) and D_80087FC0
   (previous), using the edge arrays gPathEdgeB/gPathEdgeA. Updates the
   facing and direction flags (0x100, 0x800), advances to the next point when
   the racer passes the current one (firing the lap checks), and sets
   progress = base + distance along the segment, capped at its table length.
   D_80087FCC/D_80087FD8 are scratch vectors; only x and z are used. */
void PathUpdateProgress(Racer *r)
{
    float len;
    s32 i;
    s32 j;
    s32 cur;
    s32 prev;

    i = r->index;
    j = r->prev;
    D_80087FCC.x = gPathEdgeB[i].z - gPathEdgeA[i].z;
    D_80087FCC.z = gPathEdgeA[i].x - gPathEdgeB[i].x;
    D_80087FC4 = i;
    D_80087FC0 = j;
    if (!(r->flags & 0x30)) {
        D_80087FD8.x = AngleSinCosLerp(MathAngleFromFloat(&r->heading), &D_80087FD8.z);
        if (VecDotXZ(&D_80087FCC, &D_80087FD8) > 0.0f) {
            r->flags |= 0x100;
        } else {
            r->flags &= ~0x100;
        }
    }
    if (VecDotXZ(&D_80087FCC, &r->vel) > 0.0f) {
        D_80087FCC.x = gPathEdgeA[D_80087FC0].z - gPathEdgeB[D_80087FC0].z;
        D_80087FCC.z = gPathEdgeB[D_80087FC0].x - gPathEdgeA[D_80087FC0].x;
        D_80087FD8.x = r->x - gPathEdgeB[D_80087FC0].x;
        D_80087FD8.z = r->z - gPathEdgeB[D_80087FC0].z;
        r->flags |= 0x800;
    } else {
        D_80087FD8.x = r->x - gPathEdgeA[D_80087FC4].x;
        D_80087FD8.z = r->z - gPathEdgeA[D_80087FC4].z;
        r->flags &= ~0x800;
    }
    if ((D_80087FC8 = VecDotXZ(&D_80087FCC, &D_80087FD8)) < 0.0f) {
        PathStepPoint(r);
        RacerCheckOvertake(r);
        prev = r->prev;
        cur = r->index;
        D_80087FC4 = cur;
        D_80087FC0 = prev;
        r->base = gCurPath->table[prev] + gCurPath->base;
        if (r->unk68 < 0) {
            if (r->base == D_80096A8C) {
                RacerCountLap(r);
            }
        } else if (r->base == D_80102284 && RacerCountLap(r) != 0) {
            RacerFinish(r);
        }
    }
    D_80087FD8.x = gPathEdgeB[D_80087FC0].x + gPathEdgeA[D_80087FC0].x;
    D_80087FD8.z = gPathEdgeB[D_80087FC0].z + gPathEdgeA[D_80087FC0].z;
    D_80087FCC.x = ((gPathEdgeB[D_80087FC4].x + gPathEdgeA[D_80087FC4].x) - D_80087FD8.x) * 0.5f;
    D_80087FCC.z = ((gPathEdgeB[D_80087FC4].z + gPathEdgeA[D_80087FC4].z) - D_80087FD8.z) * 0.5f;
    D_80087FD8.x = r->x - D_80087FD8.x * 0.5f;
    D_80087FD8.z = r->z - D_80087FD8.z * 0.5f;
    D_80087FCC.x = AngleSinCosLerp(AngleAtan2Lerp(D_80087FCC.x, D_80087FCC.z), &D_80087FCC.z);
    D_80087FC8 = D_80087FCC.x * D_80087FD8.x + D_80087FCC.z * D_80087FD8.z;
    len = gCurPath->table[D_80087FC4] - gCurPath->table[D_80087FC0];
    if (len < D_80087FC8) {
        D_80087FC8 = len;
    }
    r->progress = r->base + D_80087FC8;
}
