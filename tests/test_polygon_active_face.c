#include <assert.h>
#include <string.h>

#include "offroad_polygon_renderer.h"

typedef struct {
    int outside;
    int winding;
    int textureCalls;
} TestState;

static int outside(const OffroadProjectedVertex *a, const OffroadProjectedVertex *b,
                   const OffroadProjectedVertex *c, const OffroadProjectedVertex *d, void *userData) {
    TestState *state = userData;
    assert(a && b && c && d);
    return state->outside;
}

static int winding(const OffroadProjectedVertex *a, const OffroadProjectedVertex *b,
                   const OffroadProjectedVertex *c, const OffroadProjectedVertex *d, void *userData) {
    TestState *state = userData;
    assert(a && b && c && d);
    return state->winding;
}

static void texture(const OffroadFaceTextureLoad *load, OffroadDisplayCommand **cursor, void *userData) {
    TestState *state = userData;
    assert(load->image && load->palette && cursor);
    state->textureCalls++;
}

int main(void) {
    OffroadProjectedVertex source[8] = {0};
    u8 descriptor[24] = {0};
    u8 textures[1024] = {0}, palettes[1024] = {0};
    u32 offsets[256] = {0};
    OffroadPolygonTextureContext context = {textures, palettes, offsets};
    OffroadDisplayCommand commands[8];
    OffroadDisplayCommand *cursor = commands;
    TestState state = {0, 0, 0};
    descriptor[2] = 1;
    descriptor[4] = 1; descriptor[5] = 2; descriptor[6] = 3; descriptor[7] = 4;
    descriptor[8] = 5; descriptor[9] = 6; descriptor[10] = 7; descriptor[11] = 8;
    descriptor[16] = 0; descriptor[17] = 3;
    descriptor[18] = 0; descriptor[19] = 0;
    descriptor[20] = 0; descriptor[21] = 0;
    descriptor[22] = 0; descriptor[23] = 6;
    memset(commands, 0xA5, sizeof(commands));
    assert(offroad_render_active_face(descriptor, source, &context, &cursor, outside, winding, texture, &state));
    assert(state.textureCalls == 1 && cursor == commands + 4);
    assert((commands[0].w0 & 0xFFFF0000u) == 0xB2140000u);
    assert(commands[3].w0 == 0xBF000000);
    cursor = commands;
    state.outside = 1;
    assert(!offroad_render_active_face(descriptor, source, &context, &cursor, outside, winding, texture, &state));
    assert(state.textureCalls == 1 && cursor == commands);
    return 0;
}
