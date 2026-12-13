#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include POSITION_SOURCE

#define POS(e) (&(e).pos.x)
#define VEL(e) (&(e).vel.x)

float D_80105EA8;

static void check(float x, float y, float z, float scale) {
    Racer entity, before;
    float output[5] = {123.0f, 0, 0, 0, 456.0f};
    float expected[3];
    int axis;
    memset(&entity, 0xA5, sizeof(entity));
    POS(entity)[0] = -12.0f;
    POS(entity)[1] = 8.0f;
    POS(entity)[2] = -0.0f;
    VEL(entity)[0] = x;
    VEL(entity)[1] = y;
    VEL(entity)[2] = z;
    before = entity;
    D_80105EA8 = scale;
    for (axis = 0; axis < 3; axis++) {
        float v = VEL(entity)[axis];
        expected[axis] = POS(entity)[axis];
        if (fabsf(v) > 1.0f) {
            float delta = scale * v;
            expected[axis] += delta;
        }
    }
    func_80010A7C(&entity, (RacerVec3 *)(output + 1));
    assert(memcmp(&entity, &before, sizeof(entity)) == 0);
    assert(output[0] == 123.0f && output[4] == 456.0f);
    for (axis = 0; axis < 3; axis++)
        assert(memcmp(&output[axis + 1], &expected[axis], sizeof(float)) == 0 ||
               (isnan(output[axis + 1]) && isnan(expected[axis])));
    func_80010A7C(&entity, &entity.pos);
    for (axis = 0; axis < 3; axis++)
        assert(memcmp(&POS(entity)[axis], &expected[axis], sizeof(float)) == 0 ||
               (isnan(POS(entity)[axis]) && isnan(expected[axis])));
    memcpy(&entity.pos, &before.pos, sizeof(entity.pos));
    assert(memcmp(&entity, &before, sizeof(entity)) == 0);
}

int main(void) {
    float values[] = {-INFINITY, -5, -1.00000011920928955078125f, -1,
                      -0.999999940395355224609375f, -0.0f, 0.0f,
                      0.999999940395355224609375f, 1,
                      1.00000011920928955078125f, 5, INFINITY, NAN};
    float scales[] = {0, 0.25f, 1, -0.5f};
    unsigned i, j, k, s, count = 0;
    assert(offsetof(Racer, vel) == offsetof(Racer, pos) + 12);
    assert(offsetof(Racer, pos) == 0x70 || sizeof(void *) != 4);
    for (s = 0; s < sizeof(scales) / sizeof(scales[0]); s++)
        for (i = 0; i < sizeof(values) / sizeof(values[0]); i++)
            for (j = 0; j < sizeof(values) / sizeof(values[0]); j++)
                for (k = 0; k < sizeof(values) / sizeof(values[0]); k++) {
                    check(values[i], values[j], values[k], scales[s]);
                    count++;
                }
    printf("PASS: %u position-step cases, separate and in-place output\n", count);
    return 0;
}
