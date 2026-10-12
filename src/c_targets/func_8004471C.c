#include "offroad_types.h"

/* Reset a model instance without releasing its mesh or free-list linkage. */
void func_8004471C(u32 *object)
{
    u32 flags = object[0x14 / 4];
    float *auxiliary = (float *)object[0x60 / 4];
    float height;

    object[0x0C / 4] = 0;
    object[0x04 / 4] = 0;
    object[0x08 / 4] = 0;
    object[0x10 / 4] = 0;
    object[0x3C / 4] = 0;
    object[0x40 / 4] = 0;
    object[0x44 / 4] = 0;
    object[0x58 / 4] = 0;
    object[0x64 / 4] = 0;
    object[0x68 / 4] = 0;
    object[0x74 / 4] = 0;
    object[0xE0 / 4] = 0;
    object[0xE4 / 4] = 0;
    object[0xE8 / 4] = 0;
    object[0x8C / 4] = 0;
    object[0xA0 / 4] = 0;
    object[0xB4 / 4] = 0;
    object[0xC8 / 4] = 0;
    object[0x30 / 4] = 0;
    object[0x34 / 4] = 0;
    object[0x38 / 4] = 0;
    object[0xD4 / 4] = 0;
    object[0xD8 / 4] = 0;
    object[0xDC / 4] = 0;
    object[0x14 / 4] = flags & ~0x20000000U;

    height = auxiliary[0];
    ((float *)object)[0x84 / 4] = height;
    ((float *)object)[0x90 / 4] = height;
    ((float *)object)[0x98 / 4] = height;
    ((float *)object)[0xA4 / 4] = height;
    height = auxiliary[1];
    ((float *)object)[0xAC / 4] = height;
    ((float *)object)[0xB8 / 4] = height;
    ((float *)object)[0xC0 / 4] = height;
    ((float *)object)[0xCC / 4] = height;
}
