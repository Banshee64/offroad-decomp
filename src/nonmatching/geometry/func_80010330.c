#include "offroad_scheduler_matching.h"

/* Experimental reconstruction: host-tested, but not yet a byte-matching replacement. */

typedef struct RewardGeometryEntity {
    u32 flags;
    u8 unknown04[0x6C];
    float x, y, z;
} RewardGeometryEntity;
typedef struct RewardGeometryObject {
    void *primary;
    struct RewardGeometryObject *next;
    u8 unknown08[0x10];
    u8 unknown18, stage;
    u8 unknown1A[2];
    u32 reward;
    u8 unknown20[0x10];
    float x, y, z;
} RewardGeometryObject;
typedef struct RewardGeometryProgress {
    u8 unknown00[0x34];
    int stage;
} RewardGeometryProgress;
#ifndef OFFROAD_HOST_TEST
typedef char GeometryEntityPrefixCheck[(sizeof(RewardGeometryEntity) == 0x7C) ? 1 : -1];
typedef char GeometryObjectPrefixCheck[(sizeof(RewardGeometryObject) == 0x3C) ? 1 : -1];
typedef char GeometryProgressPrefixCheck[(sizeof(RewardGeometryProgress) == 0x38) ? 1 : -1];
#endif
extern RewardGeometryObject *D_801067BC;
extern RewardGeometryProgress *D_80105FA4[];
extern int D_80101B1C, D_80101F5C;
extern float D_8015E5D8, *D_8012C264, D_80103948, D_8010010C;
extern u32 D_8007F954;
extern float D_80088130[12];
extern float D_800880F0, D_800880F4;
extern float D_800880F8, D_800880FC, D_80088100, D_80088104;
extern float D_80088108, D_8008810C, D_80088110, D_80088114;
extern float D_80088118, D_8008811C;
extern float D_80088120, D_80088124, D_80088128, D_8008812C;
extern float D_80088148, D_80088150;
extern float func_80042A30(float);
extern void func_800464AC(RewardGeometryEntity *, int, int);
extern void func_8004C658(RewardGeometryObject *);

#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif

void func_80010330(RewardGeometryEntity *entity) {
    RewardGeometryObject *object, *next;
    int initialized;
    float dx, dz;
#ifdef OFFROAD_HOST_TEST
    float scaleA, scaleB;
    float x0, z0, x1, z1, x3, z3, cosine, sine;
    float *opposite;
#else
    /* Allocation experiments, not evidence of original source declarations. */
    register float scaleA __asm__("$f20");
    register float scaleB __asm__("$f22");
    register float x0 __asm__("$f12"), z0 __asm__("$f10");
    register float x1 __asm__("$f8"), z1 __asm__("$f6");
    register float x3 __asm__("$f4"), z3 __asm__("$f2");
    register float cosine __asm__("$f14"), sine __asm__("$f16");
    register float *opposite __asm__("$19");
#endif
    float *points, *shape;
    float originX, originZ;
    int difference;
    if (entity->flags & 0x20) goto done;
    object = D_801067BC;
    initialized = 0;
    if (!object) goto done;
    points = D_80088130;
    opposite = points + 9;
    do {
        next = object->next;
        if (object->stage < D_80105FA4[D_80101B1C]->stage - 1) goto remove;
        difference = object->stage - D_80101F5C;
        if (difference < 0) difference = D_80101F5C - object->stage;
        if (difference >= 2) goto advance;
        dz = object->z - entity->z;
        dx = object->x - entity->x;
        if (dz * dz + dx * dx >= D_8015E5D8) goto advance;
        if (!initialized) {
            scaleA = 1.75f;
            scaleB = 1.4f;
            if (entity->flags & 2) {
                scaleA = 2.0125f;
                scaleB = 1.6099999f; /* ROM bits 0x3FCE147A, one ULP below 1.61f. */
            }
            initialized = 1;
            shape = D_8012C264;
            cosine = D_80103948;
            sine = D_8010010C;
            x0 = shape[1];
            x0 = scaleA * x0;
            x0 = x0 * cosine;
            points[0] = x0 = x0 + scaleB * shape[6] * sine;
            z0 = shape[1];
            z0 = scaleA * z0;
            z0 = z0 * -sine;
            points[2] = z0 = z0 + scaleB * shape[6] * cosine;
            x1 = shape[4];
            x1 = scaleA * x1;
            x1 = x1 * cosine;
            points[3] = x1 = x1 + scaleB * shape[6] * sine;
            z1 = shape[4];
            z1 = scaleA * z1;
            z1 = z1 * -sine;
            points[5] = z1 = z1 + scaleB * shape[6] * cosine;
            points[6] = scaleA * shape[4] * cosine + scaleB * shape[3] * sine;
            points[8] = scaleA * shape[4] * -sine + scaleB * shape[3] * cosine;
            x3 = shape[1];
            x3 = scaleA * x3;
            x3 = x3 * cosine;
            points[9] = x3 = x3 + scaleB * shape[3] * sine;
            z3 = shape[1];
            z3 = scaleA * z3;
            z3 = z3 * -sine;
            points[11] = z3 = z3 + scaleB * shape[3] * cosine;
            D_800880F8 = x1 - x0;
            D_800880FC = z1 - z0;
            D_80088100 = x3 - x0;
            D_80088104 = z3 - z0;
            D_80088124 = func_80042A30(D_800880F8 == 0.0f ? D_80088100 :
                D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
            if (D_80088100 == 0.0f) D_80088120 = func_80042A30(D_800880F8);
            else D_80088120 = func_80042A30(D_80088104 * D_800880F8 - D_80088100 * D_800880FC);
            originX = opposite[-3];
            originZ = opposite[-1];
            D_80088108 = opposite[0] - originX;
            D_8008810C = opposite[2] - originZ;
            D_80088110 = opposite[-6] - originX;
            D_80088114 = opposite[-4] - originZ;
            D_8008812C = func_80042A30(D_80088108 == 0.0f ? D_80088110 :
                D_80088114 * D_80088108 - D_80088110 * D_8008810C);
            if (D_80088110 == 0.0f) D_80088128 = func_80042A30(D_80088108);
            else D_80088128 = func_80042A30(D_80088114 * D_80088108 - D_80088110 * D_8008810C);
            __asm__ volatile("1:" : : "f"(scaleA), "f"(scaleB));
        }
        D_800880F0 = dx - points[0];
        D_800880F4 = dz - points[2];
        D_8008811C = D_800880F8 == 0.0f ? D_800880F0 * D_80088124 :
            (D_800880F4 * D_800880F8 - D_800880F0 * D_800880FC) * D_80088124;
        if (D_80088100 == 0.0f) D_80088118 = D_800880F0 * D_80088120;
        else D_80088118 = (D_80088104 * D_800880F0 - D_800880F4 * D_80088100) * D_80088120;
        if (!(D_8008811C < 0.0f || D_80088118 < 0.0f ||
              D_8008811C > 1.0f || D_80088118 > 1.0f)) goto reward;
        D_800880F0 = dx - D_80088148;
        D_800880F4 = dz - D_80088150;
        D_8008811C = D_80088108 == 0.0f ? D_800880F0 * D_8008812C :
            (D_800880F4 * D_80088108 - D_800880F0 * D_8008810C) * D_8008812C;
        if (D_80088110 == 0.0f) D_80088118 = D_800880F0 * D_80088128;
        else D_80088118 = (D_80088114 * D_800880F0 - D_800880F4 * D_80088110) * D_80088128;
        if (D_8008811C < 0.0f || D_80088118 < 0.0f ||
            D_8008811C > 1.0f || D_80088118 > 1.0f) goto advance;
reward:
        func_800464AC(entity, object->reward & D_8007F954, 1);
remove:
        func_8004C658(object);
advance:
        object = next;
    } while (object);
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
