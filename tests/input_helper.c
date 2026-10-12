#include <assert.h>
#include <stdio.h>
#include <string.h>
#include INPUT_SOURCE

signed char D_8010398A[4][6];
u8 D_80096134[4];
int D_8006D9B4[4];
float D_8006D054[4], D_8006D014[16];
volatile float D_80103A68[4][4];
u32 D_801021FC[4];
int D_80322C70, D_8006EC20;

static unsigned total;

static void check(int x, int y, int sensitivity, int mode, int override, int enabled) {
    u32 words[4] = {0}, expected_flags = 0x80000001;
    u8 rows[4][10] = {{0}};
    int index = total % 4, i, j, ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    float expected = 0.0f, actual;
    memset((void *)D_8010398A, 0, sizeof(D_8010398A));
    for (i = 0; i < 4; i++) {
        D_801021FC[i] = expected_flags;
        for (j = 0; j < 4; j++) D_80103A68[i][j] = -9.0f;
    }
    rows[index][0] = 15; rows[index][1] = 13;
    words[index] = enabled == 1 ? 0x8000 : enabled == 2 ? 0x2000 : 0x100;
    D_8010398A[index][0] = x; D_8010398A[index][1] = y;
    D_80096134[index] = sensitivity;
    D_8006D9B4[index] = index;
    D_80322C70 = mode; D_8006EC20 = override;
    if (enabled) {
        int magnitude = ax > 75 - sensitivity ? 75 : ax;
        expected = D_8006D014[magnitude / 5] * D_8006D054[index];
        if (expected > 1.0f) expected = 1.0f;
        if (x < 0) expected = -expected;
    }
    if (mode == 5 || mode == 8 || mode == 10 || override) {
        int axis = ax >= ay ? x : y;
        if (axis < -25) expected_flags |= ax >= ay ? 0x800000 : 0x2000000;
        if (axis > 25) expected_flags |= ax >= ay ? 0x1000000 : 0x4000000;
    }
    func_80011748(words, index, rows);
    actual = D_80103A68[index][0];
    assert(memcmp(&expected, &actual, sizeof(float)) == 0);
    for (i = 0; i < 4; i++) {
        assert(D_801021FC[i] == (i == index ? expected_flags : 0x80000001));
        for (j = 0; j < 4; j++)
            if (i != index || j != 0) assert(D_80103A68[i][j] == -9.0f);
    }
    total++;
}

int main(void) {
    static const int modes[] = {0, 5, 8, 10, -1, 3};
    int x, y, mode, enabled, sensitivity, i;
    D_8006D054[0] = 0.0f; D_8006D054[1] = 0.5f;
    D_8006D054[2] = 2.0f; D_8006D054[3] = -2.0f;
    for (i = 0; i < 16; i++) D_8006D014[i] = i * 0.125f;
    for (mode = 0; mode < 6; mode++)
        for (enabled = 0; enabled < 3; enabled++)
            for (x = -128; x <= 127; x++)
                for (y = -128; y <= 127; y++)
                    check(x, y, 4, modes[mode], mode == 5, enabled);
    for (sensitivity = 0; sensitivity < 256; sensitivity++)
        for (x = -128; x <= 127; x++)
            check(x, 0, sensitivity, 0, 0, 1);
    printf("PASS: %u input-helper cases, signed axes, gates, thresholds, quantization and untouched lanes\n", total);
    return 0;
}
