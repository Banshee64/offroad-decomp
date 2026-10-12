#ifndef OFFROAD_POLYGON_RENDERER_H
#define OFFROAD_POLYGON_RENDERER_H

#include "offroad_types.h"

typedef signed short OffroadS16;

/* The upload stage consumes the first three words of each 24-byte projection record. */
typedef struct {
    s32 words[6];
} OffroadProjectedVertex;

typedef struct {
    OffroadS16 x, y, z;
    u16 flag;
    OffroadS16 s, t;
    u8 color[4];
} OffroadRdpVertex;

typedef struct {
    u32 w0, w1;
} OffroadDisplayCommand;

typedef struct {
    const u8 *textureBase;
    const u8 *paletteBase;
    const u32 *paletteOffsets;
} OffroadPolygonTextureContext;

typedef struct {
    const u8 *image;
    s32 top, left, bottom, right;
    const u8 *palette;
} OffroadFaceTextureLoad;

typedef struct {
    const OffroadProjectedVertex *records[4];
    u16 indices[4];
    int vertexCount;
} OffroadFaceVertices;

typedef struct {
    OffroadS16 s, t;
} OffroadFaceUv;

typedef struct {
    OffroadS16 minS, minT, maxS, maxT;
    u8 extremaIndices;
} OffroadFaceUvBounds;

typedef struct {
    u8 unknown00[0x1C];
    s32 lastProjectedVertex;
    u8 unknown20[8];
    s32 lastFace;
    u8 *descriptors;
} OffroadPolygonBatch;

typedef int (*OffroadPolygonPredicate)(const OffroadProjectedVertex *first,
                                       const OffroadProjectedVertex *second,
                                       const OffroadProjectedVertex *third,
                                       const OffroadProjectedVertex *fourth,
                                       void *userData);
typedef void (*OffroadTextureEmitter)(const OffroadFaceTextureLoad *load,
                                      OffroadDisplayCommand **displayCursor,
                                      void *userData);

void offroad_upload_projected_vertices(const OffroadProjectedVertex *source,
                                       int last, OffroadRdpVertex **vertexCursor,
                                       OffroadDisplayCommand **displayCursor,
                                       u8 alpha);
void offroad_emit_renderer_state_before_faces(OffroadDisplayCommand **displayCursor,
                                              u8 colorHigh, u8 colorMidHigh,
                                              u8 colorMidLow, u8 alpha);
void offroad_emit_renderer_state_after_faces(OffroadDisplayCommand **displayCursor,
                                             u8 colorHigh, u8 colorMidHigh,
                                             u8 colorMidLow, u8 alpha);
void offroad_emit_face_vertices(OffroadDisplayCommand **displayCursor,
                                const u8 *descriptor, u16 first, u16 second,
                                u16 third, u16 fourth, int vertexCount);
void offroad_emit_face_primitive(OffroadDisplayCommand **displayCursor,
                                 u16 first, u16 second, u16 third, u16 fourth,
                                 int vertexCount);
void offroad_select_face_texture(const OffroadPolygonTextureContext *context,
                                 const u8 *descriptor, s32 top, s32 left,
                                 s32 bottom, s32 right,
                                 OffroadFaceTextureLoad *load);
void offroad_decode_face_vertices(const u8 *descriptor,
                                  const OffroadProjectedVertex *source,
                                  OffroadFaceVertices *face);
void offroad_compute_zero_mode_uv_bounds(const OffroadFaceUv *uv, int vertexCount,
                                         OffroadFaceUvBounds *bounds);
void offroad_decode_packed_uv_bounds(const OffroadFaceUv *uv, u8 extremaIndices,
                                     OffroadFaceUvBounds *bounds);
int offroad_render_active_face(u8 *descriptor, const OffroadProjectedVertex *source,
                               const OffroadPolygonTextureContext *textureContext,
                               OffroadDisplayCommand **displayCursor,
                               OffroadPolygonPredicate outsideScreen,
                               OffroadPolygonPredicate invalidWinding,
                               OffroadTextureEmitter emitTexture, void *userData);
void offroad_render_polygon_batch(const OffroadPolygonTextureContext *textureContext,
                                  OffroadPolygonBatch *batch,
                                  const OffroadProjectedVertex *source,
                                  OffroadRdpVertex **vertexCursor,
                                  OffroadDisplayCommand **displayCursor,
                                  u8 alpha, u8 colorHigh, u8 colorMidHigh,
                                  u8 colorMidLow, OffroadPolygonPredicate outsideScreen,
                                  OffroadPolygonPredicate invalidWinding,
                                  OffroadTextureEmitter emitTexture, void *userData);

#endif
