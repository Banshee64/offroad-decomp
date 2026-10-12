#include <assert.h>
#include <string.h>

#include "offroad_polygon_renderer.h"

static void check(int count) {
    const u8 sOffsets[4] = {7, 5, 11, 9};
    const u8 tOffsets[4] = {6, 4, 10, 8};
    const u16 vertices[4] = {0x12, 0x34, 0x56, 0x78};
    u8 descriptor[24];
    OffroadDisplayCommand commands[5];
    OffroadDisplayCommand *cursor = commands;
    int index;
    for (index = 0; index < 24; index++) {
        descriptor[index] = (u8)(index * 19 + 3);
    }
    memset(commands, 0xA5, sizeof(commands));
    offroad_emit_face_vertices(&cursor, descriptor, vertices[0], vertices[1],
                               vertices[2], vertices[3], count);
    assert(cursor == commands + count);
    for (index = 0; index < count; index++) {
        assert(commands[index].w0 == (0xB2140000u | vertices[index]));
        assert(commands[index].w1 == ((u32)descriptor[sOffsets[index]] << 21 |
                                      (u32)descriptor[tOffsets[index]] << 5));
    }
    assert(commands[count].w0 == 0xA5A5A5A5);
}

int main(void) {
    check(3);
    check(4);
    return 0;
}
