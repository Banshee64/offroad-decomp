#include <assert.h>
#include <string.h>

#include "offroad_polygon_renderer.h"

static void check(int count) {
    const u16 first = 0x12, second = 0x3456, third = 0x789A, fourth = 0xBCDE;
    OffroadDisplayCommand commands[2];
    OffroadDisplayCommand *cursor = commands;
    u32 secondField = ((u32)(second << 1) & 0xFF) << 16;
    u32 firstField = ((u32)first << 9) & 0xFE00;
    u32 thirdField = (u32)(third << 1) & 0xFF;
    memset(commands, 0xA5, sizeof(commands));
    offroad_emit_face_primitive(&cursor, first, second, third, fourth, count);
    assert(cursor == commands + 1);
    if (count == 3) {
        assert(commands[0].w0 == 0xBF000000);
        assert(commands[0].w1 == (secondField | firstField | thirdField));
    } else {
        u32 fourthField = (u32)(fourth << 1) & 0xFF;
        assert(commands[0].w0 == (0xB1000000 | secondField | firstField | fourthField));
        assert(commands[0].w1 == (secondField | (fourthField << 8) | thirdField));
    }
    assert(commands[1].w0 == 0xA5A5A5A5);
}

int main(void) {
    check(3);
    check(4);
    return 0;
}
