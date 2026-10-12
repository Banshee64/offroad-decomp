#include <assert.h>

#include "offroad_polygon_renderer.h"

int main(void) {
    static u8 textures[0xA0000];
    u8 palettes[0x10000];
    u32 offsets[256] = {0};
    u8 descriptor[24] = {0};
    OffroadPolygonTextureContext context;
    OffroadFaceTextureLoad load;
    offsets[0x34] = 0x456;
    descriptor[1] = 0x34;
    descriptor[14] = 0x12;
    descriptor[15] = 0x34;
    context.textureBase = textures;
    context.paletteBase = palettes;
    context.paletteOffsets = offsets;
    offroad_select_face_texture(&context, descriptor, -33, 65, -97, 127, &load);
    assert(load.image == textures + 0x91A00);
    assert(load.palette == palettes + 0x8AC);
    assert(load.top == -2 && load.left == 2 && load.bottom == -4 && load.right == 3);
    return 0;
}
