#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include GEOMETRY_SOURCE
#define func_80042A30 recovered_reciprocal
#include RECIPROCAL_SOURCE
#undef func_80042A30

RewardGeometryObject *D_801067BC;
RewardGeometryProgress *D_80105FA4[2];
int D_80101B1C, D_80101F5C;
float D_8015E5D8, *D_8012C264, D_80103948, D_8010010C;
u32 D_8007F954;
float D_80088130[12];
float D_800880F0, D_800880F4, D_800880F8, D_800880FC;
float D_80088100, D_80088104, D_80088108, D_8008810C, D_80088110, D_80088114;
float D_80088118, D_8008811C, D_80088120, D_80088124, D_80088128, D_8008812C;
/* Reproduce the two overlapping ROM symbols in this host fixture. */
__asm__(".globl D_80088148\n.set D_80088148,D_80088130+24\n"
        ".globl D_80088150\n.set D_80088150,D_80088130+32");
static RewardGeometryEntity entity;
static RewardGeometryObject objects[4];
static RewardGeometryProgress progress;
static float shape[7];
static int rewards, removals, reciprocals, kinds[4], events[8], eventCount;

float func_80042A30(float value) { reciprocals++; return recovered_reciprocal(value); }
void func_800464AC(RewardGeometryEntity *e, int kind, int amount) {
    assert(e == &entity && amount == 1 && rewards < 4);
    kinds[rewards++] = kind; events[eventCount++] = 1;
}
void func_8004C658(RewardGeometryObject *o) {
    assert(o >= objects && o < objects + 4);
    removals++; events[eventCount++] = 2;
    o->next = 0; /* The caller must have saved the successor before removal. */
}
static uint32_t bits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }
static void reset(void) {
    int i;
    memset(&entity, 0, sizeof(entity)); memset(objects, 0, sizeof(objects));
    memset(D_80088130, 0, sizeof(D_80088130)); memset(shape, 0, sizeof(shape));
    rewards = removals = reciprocals = eventCount = 0;
    D_80105FA4[0] = D_80105FA4[1] = &progress;
    progress.stage = 10; D_80101B1C = 0; D_80101F5C = 10;
    D_8015E5D8 = 1000; D_80103948 = 1; D_8010010C = 0;
    D_8012C264 = shape; shape[1] = shape[3] = -1; shape[4] = shape[6] = 1;
    D_8007F954 = 3; D_801067BC = &objects[0];
    for (i = 0; i < 4; i++) { objects[i].stage = 10; objects[i].reward = i | 0xA0; }
}
int main(void) {
    int i, j, angle, flags, checked = 0;
    const float rotations[3][2] = {{1, 0}, {0, 1}, {0.6f, 0.8f}};
    assert(bits(recovered_reciprocal(0.0f)) == 0x55118488);
    assert(bits(recovered_reciprocal(-0.0f)) == 0x55118488);
    assert(recovered_reciprocal(2) == 0.5f && recovered_reciprocal(-4) == -0.25f);
    assert(bits(recovered_reciprocal(INFINITY)) == 0);
    assert(bits(recovered_reciprocal(-INFINITY)) == 0x80000000);
    assert(isnan(recovered_reciprocal(NAN)));
    reset(); entity.flags = 0x20; D_80105FA4[0] = 0; func_80010330(&entity);
    assert(!rewards && !removals && !reciprocals);
    reset(); D_801067BC = 0; func_80010330(&entity); assert(!reciprocals);
    reset(); objects[0].stage = 8; objects[0].x = 10000; func_80010330(&entity);
    assert(!rewards && removals == 1 && !reciprocals);
    reset(); objects[0].stage = 12; func_80010330(&entity); assert(!rewards && !removals);
    reset(); objects[0].stage = 255; progress.stage = 257; func_80010330(&entity);
    assert(removals == 1 && !rewards);
    for (i = 9; i <= 11; i++) {
        reset(); objects[0].stage = i; objects[0].y = 100000;
        func_80010330(&entity); assert(rewards == 1 && removals == 1 && reciprocals == 4);
    }
    reset(); objects[0].x = 1; D_8015E5D8 = 1; func_80010330(&entity);
    assert(!rewards && !reciprocals); /* Exact distance threshold is excluded. */
    reset(); objects[0].x = -1.75f; objects[0].z = 1.4f; func_80010330(&entity);
    assert(rewards == 1); /* A footprint corner is included. */
    assert(bits(D_80088130[3]) == 0x3FE00000 && bits(D_80088130[2]) == 0x3FB33333);
    reset(); entity.flags = 2; func_80010330(&entity);
    assert(bits(D_80088130[3]) == 0x4000CCCD && bits(D_80088130[2]) == 0x3FCE147A);
    reset(); objects[0].next = &objects[1]; objects[1].next = &objects[2];
    objects[0].stage = 8; func_80010330(&entity);
    assert(rewards == 2 && removals == 3 && reciprocals == 4);
    assert(kinds[0] == 1 && kinds[1] == 2);
    assert(eventCount == 5 && events[0] == 2 && events[1] == 1 && events[2] == 2 && events[3] == 1 && events[4] == 2);
    reset(); memset(shape, 0, sizeof(shape)); func_80010330(&entity);
    assert(rewards == 1 && reciprocals == 4);
    reset(); objects[0].x = NAN; func_80010330(&entity);
    assert(rewards == 1); /* Host unordered comparisons follow the recovered C. */

    /* Independent inverse-rotation rectangle oracle, away from roundoff boundaries. */
    for (flags = 0; flags <= 2; flags += 2) {
        for (angle = 0; angle < 3; angle++) {
            for (i = -10; i <= 10; i++) for (j = -10; j <= 10; j++) {
                double x, z, localX, localZ, width, height;
                int expected;
                reset(); entity.flags = flags;
                D_80103948 = rotations[angle][0]; D_8010010C = rotations[angle][1];
                objects[0].x = i * 0.27f; objects[0].z = j * 0.27f;
                x = objects[0].x; z = objects[0].z;
                localX = x * D_80103948 - z * D_8010010C;
                localZ = x * D_8010010C + z * D_80103948;
                width = flags ? 2.0125f : 1.75f;
                height = flags ? 1.6099999f : 1.4f;
                if (fabs(fabs(localX) - width) < 0.0001 || fabs(fabs(localZ) - height) < 0.0001) continue;
                expected = fabs(localX) <= width && fabs(localZ) <= height;
                func_80010330(&entity);
                assert(rewards == expected && removals == expected && reciprocals == 4);
                checked++;
            }
        }
    }
    printf("PASS: reciprocal bit patterns, caller control flow and %d geometric oracle cases\n", checked);
    return 0;
}
