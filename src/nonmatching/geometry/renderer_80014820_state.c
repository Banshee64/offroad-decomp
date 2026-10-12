#include "offroad_polygon_renderer.h"

static void emit_renderer_state(OffroadDisplayCommand **displayCursor,
                                u8 colorHigh, u8 colorMidHigh, u8 colorMidLow,
                                u8 alpha, u8 emittedAlpha, u32 renderMode) {
    OffroadDisplayCommand *display;
    if (alpha == 0xFF) {
        return;
    }
    display = *displayCursor;
    display[0].w0 = 0xE7000000;
    display[0].w1 = 0;
    display[1].w0 = 0xFA00FFFF;
    display[1].w1 = ((u32)colorHigh << 24) | ((u32)colorMidHigh << 16) |
                    ((u32)colorMidLow << 8) | emittedAlpha;
    display[2].w0 = 0xB900031D;
    display[2].w1 = renderMode;
    *displayCursor = display + 3;
}

/* Recovered from 80014954..800149F0, before descriptor iteration. */
void offroad_emit_renderer_state_before_faces(OffroadDisplayCommand **displayCursor,
                                              u8 colorHigh, u8 colorMidHigh,
                                              u8 colorMidLow, u8 alpha) {
    emit_renderer_state(displayCursor, colorHigh, colorMidHigh, colorMidLow, alpha, alpha,
                        0x00504240);
}

/* Recovered from 80014EC0..80014F5C, after descriptor iteration. */
void offroad_emit_renderer_state_after_faces(OffroadDisplayCommand **displayCursor,
                                             u8 colorHigh, u8 colorMidHigh,
                                             u8 colorMidLow, u8 alpha) {
    emit_renderer_state(displayCursor, colorHigh, colorMidHigh, colorMidLow, alpha, 0xFF,
                        0x0F0A7008);
}

/* Recovered from 80014B44..80014C74; descriptor UV bytes are 5-bit shifted. */
void offroad_emit_face_vertices(OffroadDisplayCommand **displayCursor,
                                const u8 *descriptor, u16 first, u16 second,
                                u16 third, u16 fourth, int vertexCount) {
    static const u8 sOffsets[4] = {7, 5, 11, 9};
    static const u8 tOffsets[4] = {6, 4, 10, 8};
    u16 vertices[4];
    OffroadDisplayCommand *display = *displayCursor;
    int index;
    vertices[0] = first;
    vertices[1] = second;
    vertices[2] = third;
    vertices[3] = fourth;
    for (index = 0; index < vertexCount; index++) {
        display[index].w0 = 0xB2140000 | vertices[index];
        display[index].w1 = ((u32)descriptor[sOffsets[index]] << 21) |
                            ((u32)descriptor[tOffsets[index]] << 5);
    }
    *displayCursor = display + vertexCount;
}

/* Recovered from 80014DD4..80014E9C, after texture setup. */
void offroad_emit_face_primitive(OffroadDisplayCommand **displayCursor,
                                 u16 first, u16 second, u16 third, u16 fourth,
                                 int vertexCount) {
    OffroadDisplayCommand *display = *displayCursor;
    u32 secondField = ((u32)(second << 1) & 0xFF) << 16;
    u32 firstField = ((u32)first << 9) & 0xFE00;
    u32 thirdField = (u32)(third << 1) & 0xFF;
    if (vertexCount == 3) {
        display->w0 = 0xBF000000;
        display->w1 = secondField | firstField | thirdField;
    } else {
        u32 fourthField = (u32)(fourth << 1) & 0xFF;
        display->w0 = 0xB1000000 | secondField | firstField | fourthField;
        display->w1 = secondField | (fourthField << 8) | thirdField;
    }
    *displayCursor = display + 1;
}

/* Recovered from 80014D84..80014DD4; this adapts descriptor fields for 80016FC8. */
void offroad_select_face_texture(const OffroadPolygonTextureContext *context,
                                 const u8 *descriptor, s32 top, s32 left,
                                 s32 bottom, s32 right,
                                 OffroadFaceTextureLoad *load) {
    u16 materialIndex = ((u16)descriptor[14] << 8) | descriptor[15];
    load->image = context->textureBase + ((u32)materialIndex << 7);
    load->top = top >> 5;
    load->left = left >> 5;
    load->bottom = bottom >> 5;
    load->right = right >> 5;
    load->palette = context->paletteBase + (context->paletteOffsets[descriptor[1]] << 1);
}

static u16 read_be16(const u8 *input) {
    return ((u16)input[0] << 8) | input[1];
}

/* Recovered from 80014A2C..80014B14; active face index fields begin at +16. */
void offroad_decode_face_vertices(const u8 *descriptor,
                                  const OffroadProjectedVertex *source,
                                  OffroadFaceVertices *face) {
    static const u8 offsets[4] = {18, 16, 22, 20};
    int index;
    for (index = 0; index < 4; index++) {
        u16 encoded = read_be16(descriptor + offsets[index]);
        face->indices[index] = encoded / 3;
        face->records[index] = source + face->indices[index];
    }
    face->vertexCount = face->records[0] == face->records[3] ? 3 : 4;
}

/* Recovered from 80014C84..80014D34 for descriptors whose signed byte +0 is zero. */
void offroad_compute_zero_mode_uv_bounds(const OffroadFaceUv *uv, int vertexCount,
                                         OffroadFaceUvBounds *bounds) {
    int index;
    bounds->minS = 0x2000;
    bounds->minT = 0x2000;
    bounds->maxS = 0;
    bounds->maxT = 0;
    bounds->extremaIndices = 0;
    for (index = 0; index < vertexCount; index++) {
        if (uv[index].t < bounds->minT) {
            bounds->minT = uv[index].t;
            bounds->extremaIndices = (bounds->extremaIndices & ~0xC0) | (index << 6);
        }
        if (uv[index].t > bounds->maxT) {
            bounds->maxT = uv[index].t;
            bounds->extremaIndices = (bounds->extremaIndices & ~0x0C) | (index << 2);
        }
        if (uv[index].s < bounds->minS) {
            bounds->minS = uv[index].s;
            bounds->extremaIndices = (bounds->extremaIndices & ~0x30) | (index << 4);
        }
        if (uv[index].s > bounds->maxS) {
            bounds->maxS = uv[index].s;
            bounds->extremaIndices = (bounds->extremaIndices & ~0x03) | index;
        }
    }
}

/* Recovered from 80014D3C..80014D84 for descriptors with nonzero byte +0. */
void offroad_decode_packed_uv_bounds(const OffroadFaceUv *uv, u8 extremaIndices,
                                     OffroadFaceUvBounds *bounds) {
    bounds->maxS = uv[extremaIndices & 3].s;
    bounds->maxT = uv[(extremaIndices >> 2) & 3].t;
    bounds->minS = uv[(extremaIndices >> 4) & 3].s;
    bounds->minT = uv[(extremaIndices >> 6) & 3].t;
    bounds->extremaIndices = extremaIndices;
}

/* Semantic face body assembled from the retail-tested 80014A1C..80014E9C stages. */
int offroad_render_active_face(u8 *descriptor, const OffroadProjectedVertex *source,
                               const OffroadPolygonTextureContext *textureContext,
                               OffroadDisplayCommand **displayCursor,
                               OffroadPolygonPredicate outsideScreen,
                               OffroadPolygonPredicate invalidWinding,
                               OffroadTextureEmitter emitTexture, void *userData) {
    OffroadFaceVertices face;
    OffroadFaceUv uv[4];
    OffroadFaceUvBounds bounds;
    OffroadFaceTextureLoad texture;
    int index;
    if (!(((u32)descriptor[0] << 24 | (u32)descriptor[1] << 16 |
           (u32)descriptor[2] << 8 | descriptor[3]) & 0x100)) {
        return 0;
    }
    offroad_decode_face_vertices(descriptor, source, &face);
    if (outsideScreen(face.records[0], face.records[1], face.records[2], face.records[3], userData) ||
        invalidWinding(face.records[0], face.records[1], face.records[2], face.records[3], userData)) {
        return 0;
    }
    for (index = 0; index < 4; index++) {
        static const u8 sOffsets[4] = {7, 5, 11, 9};
        static const u8 tOffsets[4] = {6, 4, 10, 8};
        uv[index].s = (OffroadS16)((u16)descriptor[sOffsets[index]] << 5);
        uv[index].t = (OffroadS16)((u16)descriptor[tOffsets[index]] << 5);
    }
    offroad_emit_face_vertices(displayCursor, descriptor, (u16)(face.indices[0] << 1),
                               (u16)(face.indices[1] << 1), (u16)(face.indices[2] << 1),
                               (u16)(face.indices[3] << 1), face.vertexCount);
    if (descriptor[0] == 0) {
        offroad_compute_zero_mode_uv_bounds(uv, face.vertexCount, &bounds);
        descriptor[0] |= bounds.extremaIndices;
    } else {
        offroad_decode_packed_uv_bounds(uv, descriptor[0], &bounds);
    }
    offroad_select_face_texture(textureContext, descriptor, bounds.minT, bounds.minS,
                                bounds.maxT, bounds.maxS, &texture);
    emitTexture(&texture, displayCursor, userData);
    offroad_emit_face_primitive(displayCursor, (u16)(face.indices[0] << 1),
                                (u16)(face.indices[1] << 1), (u16)(face.indices[2] << 1),
                                (u16)(face.indices[3] << 1), face.vertexCount);
    return 1;
}
