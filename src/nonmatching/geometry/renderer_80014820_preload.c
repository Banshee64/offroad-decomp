#include "offroad_polygon_renderer.h"

#include <stdint.h>

/* Recovered from 80014820..80014954; caller supplies last >= -1. Face emission follows. */
void offroad_upload_projected_vertices(const OffroadProjectedVertex *source,
                                       int last, OffroadRdpVertex **vertexCursor,
                                       OffroadDisplayCommand **displayCursor,
                                       u8 alpha) {
    int remaining = last + 1;
    int start = 0;
    OffroadRdpVertex *vertices = *vertexCursor;
    OffroadDisplayCommand *display = *displayCursor;
    while (remaining > 0) {
        int count = remaining < 32 ? remaining : 32;
        int index;
        for (index = 0; index < count; index++) {
            const OffroadProjectedVertex *input = &source[start + index];
            OffroadRdpVertex *output = &vertices[index];
            output->x = (OffroadS16)input->words[0];
            output->y = (OffroadS16)input->words[1];
            output->z = (OffroadS16)input->words[2];
            output->s = 0;
            output->t = 0;
            output->color[3] = alpha;
        }
        display->w0 = 0x04000000 | (((u32)(start << 1) & 0xFF) << 16) |
                      ((((u32)count << 10) | ((u32)count * 16 - 1)) & 0xFFFF);
        display->w1 = (u32)(uintptr_t)vertices;
        vertices += count;
        display++;
        start += count;
        remaining -= count;
    }
    *vertexCursor = vertices;
    *displayCursor = display;
}
