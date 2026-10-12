#include <assert.h>

#include "offroad_polygon_renderer.h"

int main(void) {
    const OffroadFaceUv uv[4] = {{10, 100}, {20, 200}, {30, 300}, {40, 400}};
    OffroadFaceUvBounds bounds;
    offroad_decode_packed_uv_bounds(uv, 0x6C, &bounds);
    assert(bounds.maxS == 10 && bounds.maxT == 400);
    assert(bounds.minS == 30 && bounds.minT == 200);
    assert(bounds.extremaIndices == 0x6C);
    return 0;
}
