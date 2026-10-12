#include <assert.h>
#include <string.h>

#include "offroad_polygon_renderer.h"

typedef struct { int textures; } TestState;

static int accept(const OffroadProjectedVertex *a, const OffroadProjectedVertex *b,
                  const OffroadProjectedVertex *c, const OffroadProjectedVertex *d, void *userData) {
    (void)a; (void)b; (void)c; (void)d; (void)userData;
    return 0;
}

static void texture(const OffroadFaceTextureLoad *load, OffroadDisplayCommand **cursor, void *userData) {
    TestState *state = userData;
    assert(load->image && load->palette && cursor);
    state->textures++;
}

int main(void) {
    OffroadProjectedVertex source[4] = {{{1, 2, 3}}, {{4, 5, 6}}, {{7, 8, 9}}, {{10, 11, 12}}};
    OffroadRdpVertex vertices[4];
    OffroadRdpVertex *vertexCursor = vertices;
    OffroadDisplayCommand commands[16];
    OffroadDisplayCommand *displayCursor = commands;
    u8 descriptor[24] = {0};
    u8 textures[1024] = {0}, palettes[1024] = {0};
    u32 offsets[256] = {0};
    OffroadPolygonTextureContext textureContext = {textures, palettes, offsets};
    OffroadPolygonBatch batch = {{0}, 3, {0}, 0, descriptor};
    TestState state = {0};
    descriptor[2] = 1;
    descriptor[4] = 1; descriptor[5] = 2; descriptor[6] = 3; descriptor[7] = 4;
    descriptor[8] = 5; descriptor[9] = 6; descriptor[10] = 7; descriptor[11] = 8;
    descriptor[16] = 0; descriptor[17] = 3;
    descriptor[18] = 0; descriptor[19] = 0;
    descriptor[20] = 0; descriptor[21] = 0;
    descriptor[22] = 0; descriptor[23] = 6;
    memset(vertices, 0xA5, sizeof(vertices));
    memset(commands, 0xA5, sizeof(commands));
    offroad_render_polygon_batch(&textureContext, &batch, source, &vertexCursor, &displayCursor,
                                 0x6D, 0x12, 0x34, 0x56, accept, accept, texture, &state);
    assert(vertexCursor == vertices + 4 && vertices[0].x == 1 && vertices[3].z == 12);
    assert(displayCursor == commands + 11 && state.textures == 1);
    assert(commands[0].w0 == 0x0400103F);
    assert(commands[1].w0 == 0xE7000000 && commands[3].w0 == 0xB900031D);
    assert(commands[4].w0 == 0xB2140000 && commands[7].w0 == 0xBF000000);
    assert(commands[8].w0 == 0xE7000000 && commands[10].w0 == 0xB900031D);
    return 0;
}
