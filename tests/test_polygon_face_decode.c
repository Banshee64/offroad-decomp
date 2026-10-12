#include <assert.h>

#include "offroad_polygon_renderer.h"

int main(void) {
    OffroadProjectedVertex source[32] = {0};
    u8 descriptor[24] = {0};
    OffroadFaceVertices face;
    descriptor[16] = 0;
    descriptor[17] = 18;
    descriptor[18] = 0;
    descriptor[19] = 9;
    descriptor[20] = 0;
    descriptor[21] = 9;
    descriptor[22] = 0;
    descriptor[23] = 27;
    offroad_decode_face_vertices(descriptor, source, &face);
    assert(face.indices[0] == 3 && face.indices[1] == 6);
    assert(face.indices[2] == 9 && face.indices[3] == 3);
    assert(face.records[0] == source + 3 && face.records[2] == source + 9);
    assert(face.vertexCount == 3);
    descriptor[21] = 12;
    offroad_decode_face_vertices(descriptor, source, &face);
    assert(face.vertexCount == 4 && face.records[3] == source + 4);
    return 0;
}
