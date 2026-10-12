#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include MOVEMENT_SOURCE

MovementStage *D_80103AFC;
MovementRecord *D_8007F8C8, *D_80103AF0;
MovementDescriptor *D_8012C2D4;
u8 *D_80090490;
int D_80101F5C;
float *D_8012C264, D_80095F9C, D_8015E5D8;
float D_80103948, D_8010010C;
MovementVector D_80096310;

static MovementStage stages[3];
static MovementRecord records[4];
static MovementDescriptor descriptor;
static MovementEntity entity;
static u8 stage_data[0x80];
static float shape[7];
static int mask, mutate, calls, step_calls, reward_calls, angle_calls;
static int codes[] = {1, 4, 0x20, 0x100, 0x4000, (-2147483647 - 1)};
static MovementVector expected_final;

static void step_oracle(MovementVector *out, MovementVector *position,
                        MovementVector *motion) {
    int i;
    for (i = 0; i < 3; i++) {
        float delta = 0.5f * motion->f[i];
        out->f[i] = fabsf(motion->f[i]) > 1.0f ?
            position->f[i] + delta : position->f[i];
    }
}

float func_8004239C(u32 angle, float *cosine) {
    assert(angle == 0x12345678 && cosine == &D_80103948);
    assert(D_80101F5C == 1 && D_8012C2D4 == &descriptor);
    assert(D_8012C264 == shape && D_80090490 == stage_data + 0x28);
    assert(D_80103AF0 == records + 2);
    assert(D_80095F9C == -3.0f && D_8015E5D8 == 9.0f);
    assert(angle_calls++ == 0 && calls == 0 && step_calls == 0);
    *cosine = 0.6f;
    return 0.8f;
}

void func_80010A7C(MovementEntity *e, MovementVector *out) {
    assert(e == &entity && angle_calls == 1);
    assert(D_80103948 == 0.6f && D_8010010C == 0.8f);
    if (step_calls++ == 0) {
        assert(calls == 0 && out == &D_80096310);
    } else {
        assert(step_calls == 2 && calls == CHECK_COUNT && out == &entity.position);
    }
    step_oracle(out, &e->position, &e->motion);
}

static int check(int ordinal, MovementEntity *e, MovementVector *out) {
    assert(e == &entity && out == &D_80096310 && step_calls == 1);
    assert(calls++ == ordinal && reward_calls == 0);
    if (mutate) {
        out->f[ordinal % 3] += (ordinal + 1) * 0.25f;
        e->motion.f[(ordinal + 1) % 3] += (ordinal + 1) * 0.5f;
    }
    return (mask & (1 << ordinal)) ? codes[ordinal] : 0;
}
int func_80009C68(MovementEntity *e, MovementVector *p) { return check(0, e, p); }
int func_8000FC1C(MovementEntity *e, MovementVector *p) { return check(1, e, p); }
int func_80007B5C(MovementEntity *e, MovementVector *p) { return check(2, e, p); }
int func_8000B570(MovementEntity *e, MovementVector *p) { return check(3, e, p); }
int func_8000AB34(MovementEntity *e, MovementVector *p) { return check(4, e, p); }
int func_8000DA7C(MovementEntity *e, MovementVector *p) { return check(5, e, p); }
void func_80010330(MovementEntity *e) {
    assert(e == &entity && calls == CHECK_COUNT && reward_calls++ == 0);
    assert(memcmp(&e->position, &expected_final, sizeof(expected_final)) == 0);
    e->unknown0C = 0x1234;
}

static void run_case(int damping, float y) {
    MovementVector motion, position, proposed;
    int i, expected = 0, result;
    memset(&entity, 0, sizeof(entity));
    entity.flags = 0x20 | (damping ? 0x04000000 : 0);
    entity.descriptor = &descriptor;
    entity.stage = 1;
    entity.index = 2;
    entity.position.f[0] = -4;
    entity.position.f[1] = 3;
    entity.position.f[2] = -0.0f;
    entity.motion.f[0] = -2;
    entity.motion.f[1] = y;
    entity.motion.f[2] = 1.01f;
    position = entity.position;
    motion = entity.motion;
    if (damping) {
        motion.f[0] *= 0.95f;
        motion.f[2] *= 0.95f;
        if (y > 0) motion.f[1] *= 0.95f;
    }
    step_oracle(&proposed, &position, &motion);
    for (i = 0; i < CHECK_COUNT; i++) {
        if (mask & (1 << i)) expected |= codes[i];
        if (mutate) {
            proposed.f[i % 3] += (i + 1) * 0.25f;
            motion.f[(i + 1) % 3] += (i + 1) * 0.5f;
        }
    }
    if (expected) step_oracle(&expected_final, &position, &motion);
    else expected_final = proposed;
    calls = step_calls = reward_calls = angle_calls = 0;
    D_8012C2D4 = 0; D_8012C264 = 0; D_80090490 = 0; D_80103AF0 = 0;
    D_80095F9C = D_8015E5D8 = D_80103948 = D_8010010C = 0;
    D_80101F5C = -1;
    result = MOVEMENT_FUNCTION(&entity);
    assert(result == expected && calls == CHECK_COUNT && reward_calls == 1);
    assert(step_calls == (expected ? 2 : 1));
    assert(memcmp(&entity.motion, &motion, sizeof(motion)) == 0);
    assert(memcmp(&D_80096310, &proposed, sizeof(proposed)) == 0);
    assert(entity.unknown0C == 0x1234);
    assert(entity.index == 2 && entity.stage == 1 && entity.descriptor == &descriptor);
}

int main(void) {
    float ys[] = {-2, -0.0f, 0.0f, 0.5f, 2};
    int damping, i, total = 0;
    D_80103AFC = stages;
    D_8007F8C8 = records;
    stages[1].data = stage_data;
    descriptor.angle = 0x12345678;
    descriptor.shape = shape;
    shape[0] = -3;
    for (mask = 0; mask < 64; mask++)
        for (mutate = 0; mutate < 2; mutate++)
            for (damping = 0; damping < 2; damping++)
                for (i = 0; i < 5; i++) { run_case(damping, ys[i]); total++; }
    printf("PASS: %d movement cases, %d checks per call\n", total, CHECK_COUNT);
    return 0;
}
