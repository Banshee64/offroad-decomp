#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include POSITION_SOURCE

float D_80105EA8;

static void check(float x, float y, float z, float scale) {
    PositionStepEntity entity, before;
    float output[5] = {123.0f, 0, 0, 0, 456.0f};
    float expected[3];
    int axis;
    memset(&entity, 0xA5, sizeof(entity));
    entity.position[0] = -12.0f;
    entity.position[1] = 8.0f;
    entity.position[2] = -0.0f;
    entity.motion[0] = x;
    entity.motion[1] = y;
    entity.motion[2] = z;
    before = entity;
    D_80105EA8 = scale;
    for (axis = 0; axis < 3; axis++) {
        float v = entity.motion[axis];
        expected[axis] = entity.position[axis];
        if (fabsf(v) > 1.0f) {
            float delta = scale * v;
            expected[axis] += delta;
        }
    }
    func_80010A7C(&entity, output + 1);
    assert(memcmp(&entity, &before, sizeof(entity)) == 0);
    assert(output[0] == 123.0f && output[4] == 456.0f);
    for (axis = 0; axis < 3; axis++)
        assert(memcmp(&output[axis + 1], &expected[axis], sizeof(float)) == 0 ||
               (isnan(output[axis + 1]) && isnan(expected[axis])));
    func_80010A7C(&entity, entity.position);
    for (axis = 0; axis < 3; axis++)
        assert(memcmp(&entity.position[axis], &expected[axis], sizeof(float)) == 0 ||
               (isnan(entity.position[axis]) && isnan(expected[axis])));
    memcpy(entity.position, before.position, sizeof(entity.position));
    assert(memcmp(&entity, &before, sizeof(entity)) == 0);
}

int main(void) {
    float values[] = {-INFINITY, -5, -1.00000011920928955078125f, -1,
                      -0.999999940395355224609375f, -0.0f, 0.0f,
                      0.999999940395355224609375f, 1,
                      1.00000011920928955078125f, 5, INFINITY, NAN};
    float scales[] = {0, 0.25f, 1, -0.5f};
    unsigned i, j, k, s, count = 0;
    assert(offsetof(PositionStepEntity, position) == 0x70);
    assert(offsetof(PositionStepEntity, motion) == 0x7C);
    assert(sizeof(PositionStepEntity) == 0x88);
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
