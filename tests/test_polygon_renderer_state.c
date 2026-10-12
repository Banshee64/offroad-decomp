#include <assert.h>
#include <string.h>

#include "offroad_polygon_renderer.h"

typedef void (*StateEmitter)(OffroadDisplayCommand **, u8, u8, u8, u8);

static void check(StateEmitter emitter, u32 renderMode, u8 emittedAlpha) {
    OffroadDisplayCommand commands[4];
    OffroadDisplayCommand *cursor = commands;
    memset(commands, 0xA5, sizeof(commands));
    emitter(&cursor, 0x12, 0x34, 0x56, 0x78);
    assert(cursor == commands + 3);
    assert(commands[0].w0 == 0xE7000000 && commands[0].w1 == 0);
    assert(commands[1].w0 == 0xFA00FFFF && commands[1].w1 == (0x12345600u | emittedAlpha));
    assert(commands[2].w0 == 0xB900031D && commands[2].w1 == renderMode);
    assert(commands[3].w0 == 0xA5A5A5A5 && commands[3].w1 == 0xA5A5A5A5);
    memset(commands, 0xA5, sizeof(commands));
    cursor = commands;
    emitter(&cursor, 1, 2, 3, 0xFF);
    assert(cursor == commands && commands[0].w0 == 0xA5A5A5A5);
}

int main(void) {
    check(offroad_emit_renderer_state_before_faces, 0x00504240, 0x78);
    check(offroad_emit_renderer_state_after_faces, 0x0F0A7008, 0xFF);
    return 0;
}
