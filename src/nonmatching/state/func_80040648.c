/* Candidate containment test in the X/Z plane. Byte-addressed fields retain
 * the retail record layout while the surrounding subsystem is still unnamed. */
#include "offroad_types.h"

extern s32 D_800949FC;
extern float D_8012C1F4[];
extern float *D_8007F87C;
extern void *D_80096364;
extern void *D_8015E5CC;
extern float *D_80096A80;

#ifdef OFFROAD_HOST_TEST
#define OFFROAD_BE16(p) (((u16)(p)[0] << 8) | (p)[1])
#define OFFROAD_SBE16(p) ((s16)OFFROAD_BE16(p))
#else
#define OFFROAD_BE16(p) (*(const u16 *)(p))
#define OFFROAD_SBE16(p) (*(const s16 *)(p))
#endif

/* 80040648..800408D0: returns whether the query point is inside the polygon. */
s32 func_80040648(const u8 *candidate, float *points, float mode) {
    s32 indices[4];
    s32 count;
    s32 edge;
    s32 inside = 0;
    float queryX;
    float queryZ;

    if (mode != 0.0f && ((float)*(const signed char *)((const u8 *)points + D_800949FC +
                                                OFFROAD_SBE16(candidate + 12) * 4 + 2) *
                         0.0078125f) * mode <= 0.0f) {
        return 0;
    }

    indices[1] = OFFROAD_SBE16(candidate + 16);
    indices[0] = OFFROAD_BE16(candidate + 18);
    indices[3] = OFFROAD_SBE16(candidate + 20);
    indices[2] = OFFROAD_BE16(candidate + 22);
    count = indices[3] == indices[2] ? 3 : 4;
    queryX = -D_8012C1F4[0];
    queryZ = -D_8012C1F4[2];

    for (edge = 0; edge < count; edge++) {
        s32 previous = edge == 0 ? count - 1 : edge - 1;
        float currentX = points[indices[edge] + 0];
        float currentZ = points[indices[edge] + 2];
        float previousX = points[indices[previous] + 0];
        float previousZ = points[indices[previous] + 2];
        if ((currentZ <= queryZ && queryZ < previousZ) ||
            (previousZ <= queryZ && queryZ < currentZ)) {
            float crossingX = (previousX - currentX) *
                              (queryZ - currentZ) / (previousZ - currentZ);
            if (queryX - currentX < crossingX) inside = !inside;
        }
    }

    if (inside) {
        for (edge = 0; edge < count; edge++) {
            float *point = points + indices[edge];
            D_8007F87C[edge * 2] = D_8012C1F4[0] + point[0];
            D_8007F87C[edge * 2 + 1] = D_8012C1F4[2] + point[2];
        }
        D_80096364 = (void *)candidate;
        D_8015E5CC = points;
        D_80096A80 = points + indices[0];
    }
    return inside;
}
#undef OFFROAD_SBE16
#undef OFFROAD_BE16
