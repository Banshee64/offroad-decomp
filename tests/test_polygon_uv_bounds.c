#include <assert.h>

#include "offroad_polygon_renderer.h"

int main(void) {
    const OffroadFaceUv triangle[3] = {{64, 160}, {32, 96}, {128, 224}};
    const OffroadFaceUv quad[4] = {{64, 160}, {32, 96}, {128, 224}, {16, 96}};
    OffroadFaceUvBounds bounds;
    offroad_compute_zero_mode_uv_bounds(triangle, 3, &bounds);
    assert(bounds.minS == 32 && bounds.maxS == 128);
    assert(bounds.minT == 96 && bounds.maxT == 224);
    assert(bounds.extremaIndices == 0x5A);
    offroad_compute_zero_mode_uv_bounds(quad, 4, &bounds);
    assert(bounds.minS == 16 && bounds.maxS == 128);
    assert(bounds.minT == 96 && bounds.maxT == 224);
    assert(bounds.extremaIndices == 0x7A);
    return 0;
}
