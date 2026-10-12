#include "offroad_polygon_renderer.h"

/* Semantic owner for 80014820..80014F90; callbacks stand in for external callees. */
void offroad_render_polygon_batch(const OffroadPolygonTextureContext *textureContext,
                                  OffroadPolygonBatch *batch,
                                  const OffroadProjectedVertex *source,
                                  OffroadRdpVertex **vertexCursor,
                                  OffroadDisplayCommand **displayCursor,
                                  u8 alpha, u8 colorHigh, u8 colorMidHigh,
                                  u8 colorMidLow, OffroadPolygonPredicate outsideScreen,
                                  OffroadPolygonPredicate invalidWinding,
                                  OffroadTextureEmitter emitTexture, void *userData) {
    int index;
    offroad_upload_projected_vertices(source, batch->lastProjectedVertex, vertexCursor,
                                      displayCursor, alpha);
    offroad_emit_renderer_state_before_faces(displayCursor, colorHigh, colorMidHigh,
                                             colorMidLow, alpha);
    for (index = 0; index <= batch->lastFace; index++) {
        offroad_render_active_face(batch->descriptors + index * 24, source, textureContext,
                                   displayCursor, outsideScreen, invalidWinding, emitTexture,
                                   userData);
    }
    offroad_emit_renderer_state_after_faces(displayCursor, colorHigh, colorMidHigh,
                                            colorMidLow, alpha);
}
