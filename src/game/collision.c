/* Ground and shape height queries (0x8003D9B4-0x8003F464).
 * Part of the object 0x8003D0A0-0x800408D0. WheelFindGround (0x8003D0A0)
 * stays in src/c_targets: it needs gCollFaceOut volatile and the functions
 * here need it plain. 0x8003F464 is parked there too; coll_face.c holds the
 * rest. */
/* module: 0x8003D9B4 0x8003F464 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_racer.h"
#include "offroad_collision.h"
#include "offroad_scene.h"
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_track.h"
#include "offroad_draw.h"

extern float FloatRecipSafe(float);
extern s32 gCollSectionOut; /* address of the area index */
extern s32 gCollFaceOut; /* address of the hit word */
extern float gCollProbeX;
extern float gCollProbeZ;
extern float gCollPointScratch;
extern u32 gObjList100Ptr, gObjList200Ptr;
extern float gCollShapeCos, gCollShapeSin;
extern float gCollLocalProbe[3];
extern float gCollItemBaseY;
extern s32 gCollNormalsOffset;
extern CollFace *gCollHitFace;
extern CollFace *gCollContactFace;

/* For the four RacerWheel records (0x68 bytes, read as words): add flags
   bit 0 to missCount, and recompute groundHeight at the wheel from the kept
   plane: groundPoint.y + (normal.x * (groundPoint.x - worldPos.x)
   + normal.z * (groundPoint.z - worldPos.z)) / normal.y. */
void WheelReprojectPlane(s32 *wheel)
{
    s32 i;

    for (i = 0; i < 4; i++, wheel += 26) {
        float *fields = (float *)wheel;
        float scale;
        float termSum;
        float termX;
        s32 bit = wheel[0];

        bit &= 1;
        if (bit) {
            bit = 1;
        }
        wheel[25] += bit;
        scale = FloatRecipSafe(fields[11]);
        termX = fields[13] - fields[7];
        termX *= fields[10];
        termSum = fields[15];
        termSum -= fields[9];
        termSum *= fields[12];
        termSum += termX;
        fields[16] = termSum * scale + fields[14];
    }
}

/* Ground height at (x, z): try the cached cell first, then every cell of
 * the area containing the point. Returns 1.1754942e-38f (FLT_MIN) on a miss.
 *
 * Matching notes (pass 44, evidence from retail's registers):
 * - The cell-cache parameter is reused as the function's scratch integer
 *   (hit word, cell offset/quotient/index, gCollHitFaceOffset copies, -1): retail
 *   loads it into v1 at entry and keeps all of those values in v1.
 * - `key` is reused for the reloaded gCollNormalOut argument (retail loads it
 *   straight into a3, early, which needs a multiply-set variable).
 * - `pointOut` carries &gCollPointScratch into both calls; being set twice keeps the
 *   la early in the cached block, as in retail.
 * - The radius load is written in both loop predecessors; jump2 merges the
 *   two tails, so the back edge jumps to the shared load (retail's
 *   `lw a0,4(s0); j` back edge) and r stays live through the loop body.
 * - Address-holding globals and fields are s32, as elsewhere for
 *   gTrackSections.
 * - `next` is a goto loop for the same reason as loop1 in 8003DE0C
 *   (a for (;;) form is a loop.c loop; nearly every word changes).
 * - The pointer parameters are copied into s32 locals at entry: retail
 *   treats them as plain words, and reuses cell as a scratch integer. */

/* Ground height at (x, z): try the cached cell first, then every cell of the
   area containing the point. Returns 1.1754942e-38f (FLT_MIN) on a miss. */
float CollGroundHeight(float x, float z, s32 *sectionOut, void *key, TrackItem **itemInOut, s32 *faceOut)
{
    s32 area = (s32)sectionOut;
    s32 cell = (s32)itemInOut;
    s32 hit = (s32)faceOut;
    TrackSection *saved = gStepSection;
    float r;
    float *pointOut;
    s32 i;
    float az;
    TrackItem *cur;
    s32 n;
    s32 *p;
    s32 q;
    float dz;
    float dx;
    float ax;

    ax = x;
    az = z;
    gCollSectionOut = area;
    gCollNormalOut = key;
    gCollLastItem = (void *)cell; /* the caller's hit-item slot */
    cur = *(TrackItem **)cell;
    gCollFaceOut = hit;
    if ((s32)cur < 0) {
        x -= cur->pos.x;
        x *= x;
        z -= cur->pos.z;
        z *= z;
        q = (s32)cur->model;
        r = ((SceneModel *)q)->radius;
        r *= r;
        gCollFaceCache = (s32 *)hit; /* hit holds the hit-word address */
        cell = *(s32 *)gCollFaceCache;
        x += z;
        if (!(r < x)) {
            if (cell >= 0) {
                gCollFaceCacheCount = 1;
            } else {
                gCollFaceCacheCount = 0;
            }
            i = gCollSectionOut;
            i = *(s32 *)i;
            i = (s32)&gTrackSections[i];
            i = (s32)((TrackSection *)i)->data;
            i = (s32)((TrackSectionData *)i)->items;
            cell = (s32)cur - i;
            cell = (u32)cell / sizeof(TrackItem);
            cell = ((s32 *)i)[-1] - cell;
            cell--;
            gCollHitCellIndex = cell;
            pointOut = &gCollPointScratch;
            key = gCollNormalOut;
            r = CollContactHeight(ax, az, cur, key, pointOut);
            cell = gCollHitFaceOffset;
            *(s32 *)gCollFaceOut = cell;
            if (r != 1.1754942e-38f) {
                goto cached;
            }
        }
    }
    gCollFaceCacheCount = 0;
    gCollProbeX = ax;
    gCollProbeZ = az;
    TrackSectionStep(&gTrackSections[*(s32 *)gCollSectionOut], ax, az);
    p = (s32 *)gStepSection->data;
    p += 10;
    cell = gStepSection->id;
    *(s32 *)gCollSectionOut = cell;
    i = *p;
    p++;
    i += *p;
    p++;
    i += *p;
    p += 4;
    n = *p;
    p++;
    i--;
    q = (s32)((TrackItem *)p)->model;
    ax = gCollProbeX;
    az = gCollProbeZ;
    r = ((SceneModel *)q)->radius;
next:
    dx = ax - ((TrackItem *)p)->pos.x;
    dx *= dx;
    x = az - ((TrackItem *)p)->pos.z;
    x *= x;
    r *= r;
    n--;
    dz = x + dx;
    z = az;
    x = ax;
    if (!(r < dz)) {
        pointOut = &gCollPointScratch;
        key = gCollNormalOut;
        r = CollContactHeight(x, z, (TrackItem *)p, key, pointOut);
        cell = gCollHitFaceOffset;
        q = gCollFaceOut;
        *(s32 *)q = cell;
        if (r != 1.1754942e-38f) {
            goto found;
        }
    }
    i--;
    p += 9;
    if (i >= 0) {
        q = (s32)((TrackItem *)p)->model;
        r = ((SceneModel *)q)->radius;
        goto next;
    }
    cell = -1;
    q = gCollFaceOut;
    *(s32 *)q = cell;
    gCollHitCellIndex = 0;
    gStepSection = saved;
    return 1.1754942e-38f;
found:
    q = (s32)gCollLastItem;
    *(s32 *)q = (s32)p;
    i = gCollSectionOut;
    n <<= 8;
    goto done;
cached:
    n = gCollHitCellIndex;
    i = gCollSectionOut;
    n <<= 8;
done:
    n |= *(s32 *)i;
    gStepSection = saved;
    gCollHitCellIndex = n;
    return r;
}

/* Ground height at (ax, az) through the cell grid: try the cached triangle
 * first, then the cell's own triangles (loop1) and the shared ones (loop2).
 * Returns 1.1754942e-38f (FLT_MIN) on a miss.
 *
 * Matching notes (pass 44, evidence from retail's registers):
 * - The triangle-cache parameter `t` is reused as the scratch integer (hit
 *   word, cell offset/quotient/index, gCollHitFaceOffset copies, -1), all in v1.
 * - `pointOut` carries &gCollPointScratch into all three calls (set more than once, so the
 *   la is scheduled early in the cached block as in retail).
 * - loop2's skip count: `count` keeps the count for the test while skip is
 *   turned into a byte offset in place (retail's s2 = (skip - 1) * 36).
 * - loop2 sums into its own `dist` (block-local, f0) while loop1 uses dz.
 * - loop1/loop2 are goto loops: a do-while loop1 is a loop.c loop and
 *   nearly every word changes.
 * - The pointer parameters are copied into s32 locals at entry: retail
 *   treats them as plain words, and reuses t as the scratch integer. */

#define T ((TrackItem *)p)

float CollGroundHeightSkip(float ax, float az, s32 *sectionOut, void *normalOut, TrackItem **itemInOut, s32 *faceOut)
{
    s32 cell = (s32)sectionOut;
    s32 t = (s32)itemInOut;
    s32 out = (s32)faceOut;
    TrackSection *saved;
    TrackItem *cachedItem;
    s32 *p;
    s32 n;
    s32 skip;
    s32 total;
    s32 off;
    float x;
    float z;
    float dx;
    float dz;
    float r;
    float res;
    float dist;
    s32 h;
    s32 count;
    float *pointOut;

    x = ax;
    z = az;
    saved = gStepSection;
    gCollSectionOut = cell;
    gCollNormalOut = normalOut;
    gCollLastItem = (TrackItem **)t;
    cachedItem = *(TrackItem **)t;
    gCollFaceOut = out;
    if ((s32)cachedItem < 0) {
        ax -= cachedItem->pos.x;
        ax *= ax;
        az -= cachedItem->pos.z;
        az *= az;
        h = (s32)cachedItem->model;
        r = ((SceneModel *)h)->radius;
        r *= r;
        h = out;
        gCollFaceCache = (s32 *)h; /* h holds the hit-word address */
        t = *(s32 *)h;
        ax += az;
        if (!(r < ax)) {
            if (t >= 0) {
                gCollFaceCacheCount = 1;
            } else {
                gCollFaceCacheCount = 0;
            }
            n = gCollSectionOut;
            n = *(s32 *)n;
            n <<= 4;
            n += (s32)gTrackSections; /* integer sum, offset first, as retail */
            n = (s32)((TrackSection *)n)->data;
            n += 0x44;
            t = (s32)cachedItem - n;
            if (t >= 0) {
                t = (u32)t / sizeof(TrackItem);
                t = ((s32 *)n)[-1] - t;
                t--;
                gCollHitCellIndex = t;
                pointOut = &gCollPointScratch;
                res = CollContactHeight(x, z, cachedItem, normalOut, pointOut);
                t = gCollHitFaceOffset;
                *(s32 *)gCollFaceOut = t;
                if (res != 1.1754942e-38f) {
                    goto hit;
                }
            }
        }
    }
    gCollFaceCacheCount = 0;
    gCollProbeX = x;
    gCollProbeZ = z;
    n = gCollSectionOut;
    n = *(s32 *)n;
    n <<= 4;
    TrackSectionStep((TrackSection *)(n + (s32)gTrackSections), x, z);
    n = (s32)gStepSection;
    p = (s32 *)((TrackSection *)n)->data;
    t = ((TrackSection *)n)->id;
    n = gCollSectionOut;
    *(s32 *)n = t;
    p += 10;
    n = *p++;
    n += *p++;
    n += *p++;
    skip = *p++;
    skip += *p++;
    skip += *p++;
    total = *p++;
    x = gCollProbeX;
    z = gCollProbeZ;
    n--;
loop1:
    total--;
    if (!(T->flags & 0x04000000)) {
        dx = x - T->pos.x;
        ax = z - T->pos.z;
        dx *= dx;
        ax *= ax;
        r = T->model->radius;
        r *= r;
        dz = ax + dx;
        az = z;
        ax = x;
        if (!(r < dz)) {
            pointOut = &gCollPointScratch;
            res = CollContactHeight(ax, az, T, gCollNormalOut, pointOut);
            t = gCollHitFaceOffset;
            *(s32 *)gCollFaceOut = t;
            if (res != 1.1754942e-38f) {
                goto found;
            }
        }
    }
    n--;
    p += 9;
    if (n >= 0) {
        goto loop1;
    }
    off = total;
    total -= skip;
    count = skip;
    skip--;
    skip *= sizeof(TrackItem);
    p = (s32 *)((u8 *)p + skip);
    if (count < off) {
        r = T->model->radius;
        n = total - 1;
loop2:
        total--;
        if (!(T->flags & 0x04000000)) {
            dx = x - T->pos.x;
            ax = z - T->pos.z;
            dx *= dx;
            ax *= ax;
            r *= r;
            dist = ax + dx;
            az = z;
            ax = x;
            if (!(r < dist)) {
                pointOut = &gCollPointScratch;
                res = CollContactHeight(ax, az, T, gCollNormalOut, pointOut);
                t = gCollHitFaceOffset;
                *(s32 *)gCollFaceOut = t;
                if (res != 1.1754942e-38f) {
                    goto found;
                }
            }
        }
        p += 9;
        r = T->model->radius;
        n--;
        if (n >= 0) {
            goto loop2;
        }
    }
    t = -1;
    h = gCollFaceOut;
    *(s32 *)h = t;
    gCollHitCellIndex = 0;
    gStepSection = saved;
    return 1.1754942e-38f;
found:
    *(TrackItem **)gCollLastItem = T; /* the caller's hit-item slot */
    n = gCollSectionOut;
    total <<= 8;
    goto done;
hit:
    total = gCollHitCellIndex;
    n = gCollSectionOut;
    total <<= 8;
done:
    total |= *(s32 *)n;
    gStepSection = saved;
    gCollHitCellIndex = total;
    return res;
}

/* Finds the first player whose timer window has not closed and returns the live
   object tagged with id, or id itself when there is none. */
u32 ObjFindTagged(u32 id, u32 now)
{
    s32 i;
    s32 elapsed;
    SceneObject *object;
    u32 key;

    for (i = 0; i < gNumPlayers; i++) {
        elapsed = now - gWindowBackEndId[i];
        if (elapsed < 0) elapsed += gTrackSectionCount;
        elapsed -= gWindowBackCount[i];
        if ((s32)gWindowAheadCount[i] >= elapsed) break;
    }
    if (i < gNumPlayers) {
        key = (id << 16) | 0x8000;
        for (object = gObjActiveList; object; object = object->next) {
            if (key == object->tag) return (u32)object;
        }
    }
    return id;
}

/* Matched as plain C in pass 57 (2026-12-08); replaces the register-pinned
 * version. Forms with retail evidence:
 * - The fourth parameter doubles as the working variable `flags` (retail a3:
 *   lh a3,24(a3), the time delta, item->flags, node->listNext, ->flags); `id` becomes
 *   the tag (a1).
 * - The search loop has its advance step above the label and again at the
 *   bottom (goto-loop habit of 8003DA6C/8003D0A0). jump2 merges the copies,
 *   so retail shows one. The label between the copy and node->tag makes the
 *   compare read node (t4), and the bottom copy makes flags' last use no
 *   earlier than node's, so CSE keeps the entry `node = flags` copy
 *   (retail move t4,a3) and reads flags for the first test and load.
 * - Separate first/second tests (retail does not merge 0x100/0x200).
 * - Every exit goes through `done` (direct returns change 24 words). */

/* Returns the input ID when unresolved, otherwise a cached or linked address. */
u32 ObjFindTaggedInList(TrackItem *item, s32 id, u32 position, u32 flags)
{
    u32 node = flags;
    u32 result = (u32)id;
    s32 i;
    u32 first;
    u32 second;

    if ((s32)flags < 0) {
        flags = (s16)OBJ_TAG_HI((SceneObject *)(unsigned long)flags);
        if (flags == result) {
            result = node;
            goto done;
        }
    }
    for (i = 0; i < gNumPlayers; i++) {
        flags = position - gWindowBackEndId[i];
        if ((s32)flags < 0) flags += gTrackSectionCount;
        flags -= gWindowBackCount[i];
        if ((s32)gWindowAheadCount[i] >= (s32)flags) break;
    }
    if (i == gNumPlayers) goto done;
    second = (u32)id << 16;
    flags = item->flags;
    first = flags & 0x100;
    id = second | 0x8000;
    if (first) node = gObjList100Ptr;
    second = flags & 0x200;
    if (second) node = gObjList200Ptr;
    if (first) goto search;
    if (second) goto search;
    node = (u32)gObjLinkedListPtr;
search:
    flags = (u32)(unsigned long)((SceneObject *)(unsigned long)node)->listNext;
    if (!flags) goto done;
    node = flags;
loop:
    if (((SceneObject *)(unsigned long)node)->tag == (u32)id) {
        flags = ((SceneObject *)(unsigned long)node)->flags;
        second = flags & 0x800;
        if (!second) {
            result = node;
            goto done;
        }
        result = ((SceneObject *)(unsigned long)node)->slot;
        if ((s32)result < 0) goto done;
        result = node;
        goto done;
    }
    flags = (u32)(unsigned long)((SceneObject *)(unsigned long)node)->listNext;
    if (!flags) goto done;
    node = flags;
    goto loop;
done:
    return result;
}

/* As CollShapeHeight, but flag 8 records go to CollShapeHeightMesh first. */
float CollShapeHeightAny(float x, float z, TrackItem *record, float *normalOut)
{
    s32 flags = record->flags;
    float result;
    SceneModel *model;

    gCollNormalOut = normalOut;
    if (flags & 8) {
        return CollShapeHeightMesh(x, z, record, normalOut, flags & 1);
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        model = record->model;
        result = CollShapeHeightLocal(record->pos.x - x, record->pos.z - z, record, normalOut, record, (float *)model); /* the model, read as words */
    } else {
        result = CollShapeHeightRot(x, z, record, normalOut, record);
    }
    return result;
}

/* Record the query point, then test it against shape: flag 1 shapes
   relative to their origin via CollShapeHeightLocal, the rest via CollShapeHeightRot. */
float CollShapeHeight(float x, float z, TrackItem *shape, float *normalOut)
{
    s32 flag = shape->flags;
    float result;

    gCollNormalOut = normalOut;
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flag & 1) {
        SceneModel *model = shape->model;
        result = CollShapeHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, normalOut, shape, (float *)model); /* the model, read as words */
    } else {
        result = CollShapeHeightRot(x, z, shape, normalOut, shape);
    }
    return result;
}

/* Rotate the probe offset (gCollProbeX/Z - object->pos) into the object's
 * frame by its yaw (sin/cos kept in gCollShapeSin/Cos) and pass it to
 * CollShapeHeightLocal. The first three arguments are unused; the yaw goes
 * in the Local call's (unused) record slot. */
float CollShapeHeightRot(float unusedX, float unusedZ, TrackItem *unusedShape, float *normalOut, TrackItem *object)
{
    s32 yaw = object->yaw;
    SceneModel *model = object->model;
    float sinYaw = AngleSinCosLerp(yaw, &gCollShapeCos);
    float dz = gCollProbeZ - object->pos.z;
    float dx = gCollProbeX - object->pos.x;
    gCollShapeSin = sinYaw;
    return CollShapeHeightLocal(sinYaw * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + sinYaw * dx),
                  (TrackItem *)yaw, normalOut, object, (float *)model); /* yaw fills the unused slot; the model is read as words */
}

/* Ground height under (x, z) for a shape's surface: rejects points outside
   the bounds p[1..6], selects the surface normal into gCollNormalOut (rotated by
   the cached cos/sin when the shape is not axis-aligned) and returns the
   plane height above the level base, or 1.1754942e-38f (FLT_MIN) on a miss.
   unusedRecord/unusedNormalOut are never read (CollShapeHeightRot passes
   the yaw as the record). The retail source reuses a few float
   temporaries (and p: bounds, then the normal) for every role; the
   register allocation depends on that reuse. */
float CollShapeHeightLocal(float x, float z, TrackItem *unusedShape, float *unusedNormalOut, TrackItem *shape, float *p)
{
    s32 outside;
    s32 n;
    s8 *normal;
    float *xformVert;
    float base;
    float invNy;
    float nx;
    float ny;
    float pz;
    float dx;
    float dz;
    float xlo;

    outside = 0;
    xlo = p[1] + x;
    pz = p[3] + z;
    if (!(xlo > 0.0f)) {
        nx = p[4] + x;
        if (nx < 0.0f) {
            outside = 1;
        }
        nx = p[6] + z;
        if (!(pz > 0.0f)) {
            if (nx < 0.0f) {
                outside = 1;
            }
            ny = shape->pos.y;
            gCollLocalProbe[0] = x;
            gCollItemBaseY = ny;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                n = ((s32 *)p)[7];
                n++;
                gCollNormalsOffset = n * 12;
                if (CollFindFace24((SceneModel *)p) != 0) { /* p holds the model here */
                    n = COLL_FACE_NORMAL(gCollHitFace);
                    normal = (s8 *)gStepSection; /* CollPointInFace left the vertex base here */
                    base = gCollHitVertex->y;
                    p = gCollNormalOut;
                    base += gCollItemBaseY;
                    xformVert = &gXformVertsPtr->x;
                    normal += n * 4;
                    n = shape->flags;
                    normal += gCollNormalsOffset;
                    if (n & 1) {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        p[0] = nx;
                        nx = normal[1] * 0.0078125f;
                        p++;
                        p[0] = ny;
                        p[1] = nx;
                        dx = xformVert[0];
                        dz = xformVert[1];
                    } else {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        dx = gCollShapeCos;
                        x = dx * nx;
                        dz = gCollShapeSin;
                        nx *= dz;
                        p++;
                        p[0] = ny;
                        ny = normal[1] * 0.0078125f;
                        z = dz * ny;
                        ny *= dx;
                        z += x;
                        ny -= nx;
                        p[-1] = z;
                        p[1] = ny;
                        nx = xformVert[0];
                        nx -= gCollLocalProbe[0];
                        pz = xformVert[1];
                        pz -= gCollLocalProbe[2];
                        x = dx * nx;
                        z = dz * pz;
                        pz *= dx;
                        dz *= nx;
                        dx = x + z;
                        dz = pz - dz;
                        dx += shape->pos.x;
                        dz += shape->pos.z;
                        dx -= gCollProbeX;
                        dz -= gCollProbeZ;
                    }
                    invNy = FloatRecipSafe(p[0]);
                    pz = p[-1] * dx;
                    x = p[1] * dz;
                    x += pz;
                    nx = invNy * x;
                    return nx + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}

/* Set gCollNormalOut and run CollShapeHeightMesh on shape, local when its
 * flags bit 0 is set. x and z pass through as raw float bits. */
float CollShapeHeightMeshCall(float x, float z, TrackItem *shape, float *normalOut)
{
    s32 bit = shape->flags & 1;

    gCollNormalOut = normalOut;
    return CollShapeHeightMesh(x, z, shape, normalOut, bit);
}

/* Ground height under (x, z) for a shape: like CollShapeHeightLocal, but takes
   world coordinates and, unless `local` is set, first rotates them into the
   shape's frame with AngleSinCosLerp (sin returned, cos to gCollShapeCos), and
   calls CollFindFace28 to select the surface (hit flag in gObjLastAlloc). */
float CollShapeHeightMesh(float x, float z, TrackItem *shape, float *unusedNormalOut, s32 local)
{
    s32 outside;
    s32 n;
    s8 *normal;
    float *p;
    float *xformVert;
    float base;
    float c;
    float nx;
    float ny;
    float pz;
    float dx;
    float dz;
    float xlo;

    gCollProbeX = x;
    gCollProbeZ = z;
    if (local) {
        x -= shape->pos.x;
        p = (float *)shape->model;
        z -= shape->pos.z;
    } else {
        p = (float *)shape->model;
        nx = AngleSinCosLerp(shape->yaw, &gCollShapeCos);
        x = gCollProbeX;
        x -= shape->pos.x;
        base = gCollShapeCos;
        z = gCollProbeZ;
        z -= shape->pos.z;
        ny = nx * x;
        x *= base;
        c = nx * z;
        z *= base;
        x = c - x;
        z += ny;
        gCollShapeSin = nx;
        z = 0.0f - z;
    }
    outside = 0;
    xlo = p[1] + x;
    pz = p[3] + z;
    if (!(xlo > 0.0f)) {
        nx = p[4] + x;
        if (nx < 1.0f) {
            outside = 1;
        }
        nx = p[6] + z;
        if (!(pz > 0.0f)) {
            if (nx < 0.0f) {
                outside = 1;
            }
            ny = shape->pos.y;
            gCollLocalProbe[0] = x;
            gCollItemBaseY = ny;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                n = ((s32 *)p)[7];
                n++;
                gCollNormalsOffset = n * 12;
                CollFindFace28((SceneModel *)p); /* p holds the shape model here */
                normal = (s8 *)gStepSection; /* CollPointInFace left the vertex base here */
                base = gCollHitVertex->y;
                base += gCollItemBaseY;
                n = gCollHitFace->normal;
                if (gObjLastAlloc != 0) {
                    normal += (n >> 16) * 4;
                    normal += gCollNormalsOffset;
                    n = shape->flags;
                    p = gCollNormalOut;
                    xformVert = &gXformVertsPtr->x;
                    if (n & 1) {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        p[0] = nx;
                        nx = normal[1] * 0.0078125f;
                        p++;
                        p[0] = ny;
                        p[1] = nx;
                        dx = xformVert[0];
                        dz = xformVert[1];
                    } else {
                        p++;
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        dx = gCollShapeCos;
                        x = dx * nx;
                        dz = gCollShapeSin;
                        nx *= dz;
                        p[0] = ny;
                        ny = normal[1] * 0.0078125f;
                        z = dz * ny;
                        ny *= dx;
                        z += x;
                        ny -= nx;
                        p[-1] = z;
                        p[1] = ny;
                        nx = xformVert[0];
                        nx -= gCollLocalProbe[0];
                        pz = xformVert[1];
                        pz -= gCollLocalProbe[2];
                        x = dx * nx;
                        z = dz * pz;
                        pz *= dx;
                        dz *= nx;
                        dx = x + z;
                        dz = pz - dz;
                        dx += shape->pos.x;
                        dz += shape->pos.z;
                        dx -= gCollProbeX;
                        dz -= gCollProbeZ;
                    }
                    c = FloatRecipSafe(p[0]);
                    pz = p[-1] * dx;
                    x = p[1] * dz;
                    x += pz;
                    nx = c * x;
                    return nx + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}

/* Test point (x, z) against `shape` by its kind: flag 8 shapes via
   CollItemHeightYaw, flag 1 shapes relative to their origin via CollContactHeightLocal,
   the rest via CollContactHeightRot. Records the query in gCollNormalOut/gCollPointOut
   and the point in gCollProbeX/gCollProbeZ. */
float CollContactHeight(float x, float z, TrackItem *shape, float *key, float *pointOut)
{
    u32 flags = shape->flags;
    float result;
    SceneModel *model;

    gCollNormalOut = key;
    gCollPointOut = pointOut;
    if (flags & 8) {
        return CollItemHeightYaw(x, z, shape, key, pointOut, flags);
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        model = shape->model;
        result = CollContactHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, key, pointOut, shape, (float *)model); /* the model, read as words */
    } else {
        result = CollContactHeightRot(x, z, shape, key, pointOut, shape);
    }
    return result;
}

/* Body variant of CollContactHeight: dispatch the point test on the body's
   flags word (0x14). */
float CollObjContactHeight(float x, float z, SceneObject *body, float *key, float *pointOut)
{
    u32 flags = body->flags;
    float result;
    s32 model;

    gCollNormalOut = key;
    gCollPointOut = pointOut;
    if (flags & 8) {
        return CollObjHeightYaw(x, z, body, key, pointOut, flags);
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        model = (s32)body->model;
        result = CollObjMeshHeight(body->pos.x - x, body->pos.z - z, body, key, pointOut, body, (float *)model); /* the model, read as words */
    } else {
        result = CollObjHeightRotated(x, z, body, key, pointOut, body, flags);
    }
    return result;
}

/* Like CollContactHeight without the flag-8 case. Note: retail reads the
   flags through a pointer that is never initialised (it uses whatever is
   in v0 on entry); `unset` reproduces that. */
float CollContactHeightNoMesh(float x, float z, TrackItem *shape, float *key, float *pointOut)
{
    TrackItem *unset;
    float result;
    u32 flags = unset->flags;
    SceneModel *model;

    gCollNormalOut = key;
    gCollProbeX = x;
    gCollProbeZ = z;
    gCollPointOut = pointOut;
    if (flags & 1) {
        model = shape->model;
        result = CollContactHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, key, pointOut, shape, (float *)model); /* the model, read as words */
    } else {
        result = CollContactHeightRot(x, z, shape, key, pointOut, shape);
    }
    return result;
}

/* Sibling of CollShapeHeightRot with the extra point-out argument: rotate
 * the probe offset into the object's frame by its yaw (sin/cos kept in
 * gCollShapeSin/Cos) and forward it to CollContactHeightLocal. The first
 * three arguments are unused; the yaw goes in the Local call's unused
 * record slot. */
float CollContactHeightRot(float unusedX, float unusedZ, TrackItem *unusedShape, float *key, float *pointOut, TrackItem *object)
{
    s32 yaw = object->yaw;
    SceneModel *model = object->model;
    float sinYaw = AngleSinCosLerp(yaw, &gCollShapeCos);
    float dz = gCollProbeZ - object->pos.z;
    float dx = gCollProbeX - object->pos.x;
    gCollShapeSin = sinYaw;
    return CollContactHeightLocal(sinYaw * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + sinYaw * dx),
                  (TrackItem *)yaw, key, pointOut, object, (float *)model); /* yaw fills the unused slot; the model is read as words */
}

/* Ground height under a bounded shape (856 bytes). Matching notes:
 * - The output vector pointer `out` is advanced in each branch (`out += 2`
 *   in the then-branch, `out++` in the else-branch). combine folds the
 *   increments into the store offsets, but `out` is then set more than once,
 *   so sched1 no longer sinks its load to the end of the block
 *   (birthing_insn_p); out then conflicts with surf and gets a2, surf a3.
 * - `hit = COLL_FACE_NORMAL(surf);` before `p = gCollNormalOut;`; in the else-branch
 *   out[2] is stored and dz adjusted before out[1].
 */

/* Ground height under shape-local (x, z) within the model bounds p[1..6]:
 * find the face (CollFindFace24Cached), store the face normal (rotated by
 * the cached cos/sin unless flags bit 0) in gCollNormalOut, the world
 * contact point in gCollPointOut and the face in gCollContactFace, and
 * return the plane height; 1.1754942e-38f (FLT_MIN) on a miss. The three
 * unused arguments mirror the caller's record, normal-out and point-out. */
float CollContactHeightLocal(float x, float z, TrackItem *unusedShape, float *unusedNormalOut, float *unusedPointOut, TrackItem *shape, float *p)
{
    s32 outside;
    s32 hit;
    s8 *normal;
    CollFace *surf;
    RacerVec3 *hitVertex;
    float *xformVert;
    float *out;
    float base;
    float invNy;
    float nx;
    float ny;
    float nz;
    float px;
    float pz;
    float dx;
    float dz;
    float xlo;
    float zlo;
    float xhi;

    outside = 0;
    xlo = p[1] + x;
    zlo = p[3] + z;
    if (!(xlo > 0.0f)) {
        nx = p[4] + x;
        if (nx < 0.0f) {
            outside = 1;
        }
        nx = p[6] + z;
        if (!(zlo > 0.0f)) {
            if (nx < 0.0f) {
                outside = 1;
            }
            ny = shape->pos.y;
            gCollLocalProbe[0] = x;
            gCollItemBaseY = ny;
            if (outside == 0) {
                gCollLocalProbe[2] = z;
                hit = ((s32 *)p)[7];
                hit++;
                gCollNormalsOffset = hit * 12;
                hit = CollFindFace24Cached((SceneModel *)p); /* p holds the model here */
                normal = (s8 *)gStepSection; /* CollPointInFace left the vertex base here */
                hitVertex = gCollHitVertex;
                surf = gCollHitFace;
                if (hit != 0) {
                    base = hitVertex->y;
                    hit = COLL_FACE_NORMAL(surf);
                    p = gCollNormalOut;
                    xformVert = &gXformVertsPtr->x;
                    base += gCollItemBaseY;
                    gCollContactFace = surf;
                    hit = gCollNormalsOffset + hit * 4;
                    normal += hit;
                    hit = shape->flags;
                    out = gCollPointOut;
                    if (hit & 1) {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        p[0] = nx;
                        nx = normal[1] * 0.0078125f;
                        p++;
                        p[0] = ny;
                        p[1] = nx;
                        dx = xformVert[0];
                        dz = xformVert[1];
                        dx += gCollProbeX;
                        dz += gCollProbeZ;
                        out[0] = dx;
                        out[1] = base;
                        out += 2;
                        *out = dz;
                        dx = xformVert[0];
                        dz = xformVert[1];
                    } else {
                        nx = normal[3] * 0.0078125f;
                        ny = normal[2] * 0.0078125f;
                        dx = gCollShapeCos;
                        x = dx * nx;
                        dz = gCollShapeSin;
                        nx *= dz;
                        p++;
                        p[0] = ny;
                        ny = normal[1] * 0.0078125f;
                        z = dz * ny;
                        ny *= dx;
                        z += x;
                        ny -= nx;
                        p[-1] = z;
                        p[1] = ny;
                        nx = xformVert[0];
                        nx -= gCollLocalProbe[0];
                        ny = xformVert[1];
                        ny -= gCollLocalProbe[2];
                        x = dx * nx;
                        z = dz * ny;
                        ny *= dx;
                        dz *= nx;
                        dx = x + z;
                        dz = ny - dz;
                        dx += shape->pos.x;
                        dz += shape->pos.z;
                        out[0] = dx;
                        dx -= gCollProbeX;
                        out[2] = dz;
                        dz -= gCollProbeZ;
                        out++;
                        *out = base;
                    }
                    invNy = FloatRecipSafe(p[0]);
                    ny = p[-1] * dx;
                    x = p[1] * dz;
                    x += ny;
                    nx = invNy * x;
                    return nx + base;
                }
            }
        }
    }
    return 1.1754942e-38f;
}

/* Like CollContactHeightNoMesh for the model-backed shapes: store the probe point,
 * then either sample the shape's own surface (flag 1, relative to the
 * shape position) or the world surface through CollObjHeightRotated. */
float CollObjHeightNoYaw(float x, float z, SceneObject *obj, float *normalOut, float *pointOut)
{
    s32 flags = obj->flags;
    float result;

    gCollNormalOut = normalOut;
    gCollProbeX = x;
    gCollProbeZ = z;
    gCollPointOut = pointOut;
    if (flags & 1) {
        s32 model = (s32)obj->model;

        result = CollObjMeshHeight(obj->pos.x - x, obj->pos.z - z, obj, normalOut, pointOut, obj, (float *)model); /* the model, read as words */
    } else {
        result = CollObjHeightRotated(x, z, obj, normalOut, pointOut, obj, flags);
    }
    return result;
}
