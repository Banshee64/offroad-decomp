#include "offroad_model_geometry.h"

/*
 * This is a ROM-tested semantic model of the selector tail in 80011EA0.
 * Distance is already adjusted by the caller's context-dependent biases.
 * Context rejection and the distance store are outside this helper's scope.
 * The original code is an internal branch target, so this is intentionally
 * not wired into the ROM replacement table yet.
 */
int offroad_select_model_lod(u32 flags, s32 distance) {
    int forceLowerLod = ((flags >> 6) ^ 1) & 1;

    if (!(flags & 0x20)) {
        return 0;
    }
    if (flags & 0x2080) {
        if (flags & 0x2000) {
            if (distance < 0x1000) {
                return 0;
            }
            if (distance < 0x2400) {
                return 1;
            }
            return 2;
        }
        if (distance < 0x2C00) {
            return 0;
        }
        if (forceLowerLod || distance < 0x3400) {
            return 1;
        }
        return 2;
    }
    if (distance < 0x1C00) {
        return 0;
    }
    if (forceLowerLod || distance < 0x2400) {
        return 1;
    }
    return 2;
}

u32 offroad_model_lod_offset(int lod) {
    return OFFROAD_SUBMESH_LOD_OFFSET + (u32)lod * OFFROAD_SUBMESH_LOD_STRIDE;
}
