#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "offroad_polygon_renderer.h"

static void check_case(int last) {
    OffroadProjectedVertex input[66];
    OffroadRdpVertex output[66];
    OffroadDisplayCommand commands[4];
    OffroadRdpVertex *vertices = output;
    OffroadDisplayCommand *display = commands;
    int count = last + 1;
    int i;
    memset(output, 0xA5, sizeof(output));
    memset(commands, 0xA5, sizeof(commands));
    for (i = 0; i < 66; i++) {
        input[i].words[0] = 0x12340000 | (i - 33);
        input[i].words[1] = 0x56780000 | (i + 1);
        input[i].words[2] = 0x9ABC0000 | (i + 2);
    }
    offroad_upload_projected_vertices(input, last, &vertices, &display, 0x6D);
    assert(vertices == output + (count < 0 ? 0 : count));
    assert(display == commands + (count <= 0 ? 0 : (count + 31) / 32));
    for (i = 0; i < 66; i++) {
        if (i <= last) {
            assert(output[i].x == (OffroadS16)(i - 33));
            assert(output[i].y == (OffroadS16)(i + 1));
            assert(output[i].z == (OffroadS16)(i + 2));
            assert(output[i].s == 0 && output[i].t == 0);
            assert(output[i].color[3] == 0x6D);
            assert(output[i].flag == (u16)0xA5A5);
            assert(output[i].color[0] == 0xA5 && output[i].color[1] == 0xA5 && output[i].color[2] == 0xA5);
        }
    }
    if (count > 0) {
        int first = count < 32 ? count : 32;
        assert(commands[0].w0 == (0x04000000u | ((u32)first << 10) | ((u32)first * 16 - 1)));
        assert(commands[0].w1 == (u32)(uintptr_t)output);
        if (count > 32) {
            int second = count - 32 < 32 ? count - 32 : 32;
            assert(commands[1].w0 == (0x04000000u | (64u << 16) | ((u32)second << 10) | ((u32)second * 16 - 1)));
            assert(commands[1].w1 == (u32)(uintptr_t)(output + 32));
        }
        if (count > 64) {
            assert(commands[2].w0 == (0x04000000u | (128u << 16) | (2u << 10) | 31u));
            assert(commands[2].w1 == (u32)(uintptr_t)(output + 64));
        }
    }
}

int main(void) {
    check_case(-1);
    check_case(0);
    check_case(1);
    check_case(31);
    check_case(32);
    check_case(65);
    return 0;
}
