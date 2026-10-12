#include "offroad_types.h"

static s32 signed_half(const u8 *p) {
    u32 value = ((u32)p[0] << 8) | p[1];
    return value >= 0x8000 ? (s32)value - 0x10000 : (s32)value;
}

/* 80014038..80014158: output order matches texture top/left/bottom/right. */
void offroad_direct_face_bounds(u8 *descriptor, const u8 *vertices,
                                int count, s32 *bounds) {
    u32 selectors = descriptor[0];
    int i;
    if (selectors == 0) {
        bounds[0] = bounds[1] = 0x2000;
        bounds[2] = bounds[3] = 0;
        for (i = 0; i < count; i++) {
            s32 s = signed_half(vertices + i * 16 + 8);
            s32 t = signed_half(vertices + i * 16 + 10);
            if (t < bounds[0]) {
                bounds[0] = t;
                selectors = (selectors & ~0xC0u) | (i << 6);
            }
            if (t > bounds[2]) {
                bounds[2] = t;
                selectors = (selectors & ~0x0Cu) | (i << 2);
            }
            if (s < bounds[1]) {
                bounds[1] = s;
                selectors = (selectors & ~0x30u) | (i << 4);
            }
            if (s > bounds[3]) {
                bounds[3] = s;
                selectors = (selectors & ~3u) | i;
            }
        }
        descriptor[0] = selectors;
    } else {
        bounds[0] = signed_half(vertices + ((selectors >> 6) & 3) * 16 + 10);
        bounds[1] = signed_half(vertices + ((selectors >> 4) & 3) * 16 + 8);
        bounds[2] = signed_half(vertices + ((selectors >> 2) & 3) * 16 + 10);
        bounds[3] = signed_half(vertices + (selectors & 3) * 16 + 8);
    }
}

/* Arithmetic right shift, expressed portably for negative halfword inputs. */
static s32 pixel_coordinate(s32 value) {
    return value >= 0 ? value / 32 : -((-value + 31) / 32);
}

void offroad_direct_face_texture(const u8 *descriptor, const s32 *bounds,
                                 u32 imageBase, u32 paletteBase,
                                 const u8 *paletteOffsets, u32 *arguments) {
    const u8 *entry = paletteOffsets + descriptor[1] * 4;
    u32 palette = ((u32)entry[0] << 24) | ((u32)entry[1] << 16) |
                  ((u32)entry[2] << 8) | entry[3];
    int i;
    arguments[0] = imageBase + ((((u32)descriptor[14] << 8) | descriptor[15]) << 7);
    for (i = 0; i < 4; i++) arguments[i + 1] = (u32)pixel_coordinate(bounds[i]);
    arguments[5] = paletteBase + palette * 2;
}

/* Semantic stages of 80013E7C; byte buffers represent big-endian runtime memory.
 * Indices are address units, not evidence of an eight-byte record stride. */
int offroad_direct_face_offsets(const u8 *descriptor, u32 *offsets) {
    int i;
    const int fields[4] = {18, 16, 22, 20};
    for (i = 0; i < 4; i++) {
        int at = fields[i];
        offsets[i] = (((u32)descriptor[at] << 8) | descriptor[at + 1]) * 8;
    }
    return offsets[0] == offsets[3] ? 3 : 4;
}

void offroad_direct_face_upload(const u8 *descriptor, const u8 *source,
                                u8 *vertices, u8 alpha) {
    u32 offsets[4];
    const int sFields[4] = {7, 5, 11, 9};
    const int tFields[4] = {6, 4, 10, 8};
    int count = offroad_direct_face_offsets(descriptor, offsets);
    int i, axis;
    for (i = 0; i < count; i++) {
        u8 *output = vertices + i * 16;
        const u8 *input = source + offsets[i];
        u32 s = (u32)descriptor[sFields[i]] << 5;
        u32 t = (u32)descriptor[tFields[i]] << 5;
        for (axis = 0; axis < 3; axis++) {
            output[axis * 2] = input[axis * 4 + 2];
            output[axis * 2 + 1] = input[axis * 4 + 3];
        }
        output[8] = s >> 8;
        output[9] = s;
        output[10] = t >> 8;
        output[11] = t;
        output[15] = alpha;
    }
}
