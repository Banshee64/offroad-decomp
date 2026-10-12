#include "offroad_types.h"

/* Serialized model words have integer/pointer or float interpretations.
 * Keep the unclassified runtime fields offset-named until their consumers
 * establish their meaning. Pointers here are the N64's 32-bit addresses. */
typedef union ModelWord {
    u32 bits;
    float scalar;
    union ModelWord *pointer;
} ModelWord;

extern ModelWord *D_8007F838;
extern ModelWord *D_8012C334;

/* Pop one runtime object and initialize it from the 17-word model template.
 * As in the retail routine, the caller must supply a nonempty free list. */
ModelWord *func_80044598(ModelWord *template)
{
    ModelWord *object = D_8007F838;
    ModelWord *auxiliary;
    u32 auxiliaryMesh;
    float height;

    D_8007F838 = object[0].pointer;
    /* Preserve publication of the free-list head before template reads. */
    __asm__ volatile("" : : : "memory");
    object[0x14 / 4].bits = (template++)->bits;
    object[0x54 / 4].bits = (template++)->bits;
    object[0x48 / 4].bits = (template++)->bits;
    object[0x60 / 4].bits = (template++)->bits;
    object[0x6C / 4].scalar = (template++)->scalar;
    object[0x70 / 4].scalar = (template++)->scalar;
    object[0x88 / 4].bits = (template++)->bits;
    object[0x9C / 4].bits = (template++)->bits;
    object[0x78 / 4].scalar = (template++)->scalar;
    object[0x7C / 4].scalar = (template++)->scalar;
    object[0xB0 / 4].bits = (template++)->bits;
    object[0xC4 / 4].bits = (template++)->bits;
    object[0x80 / 4].scalar = (template++)->scalar;
    object[0x94 / 4].scalar = (template++)->scalar;
    object[0xA8 / 4].scalar = (template++)->scalar;
    object[0xBC / 4].scalar = template->scalar;
    auxiliaryMesh = template[1].bits;
    auxiliary = object[0x60 / 4].pointer;

    object[0x00 / 4].bits = 0;
    object[0x0C / 4].bits = 0;
    object[0x04 / 4].bits = 0;
    object[0x08 / 4].bits = 0;
    object[0x10 / 4].bits = 0;
    object[0x18 / 4].bits = 0;
    object[0x1C / 4].bits = 0;
    object[0x3C / 4].bits = 0;
    object[0x40 / 4].bits = 0;
    object[0x44 / 4].bits = 0;
    object[0x58 / 4].bits = 0;
    object[0x5C / 4].bits = 255;
    object[0x64 / 4].bits = 0;
    object[0x68 / 4].bits = 0;
    object[0x74 / 4].bits = 0;
    object[0xE0 / 4].bits = 0;
    object[0xE4 / 4].bits = 0;
    object[0xE8 / 4].bits = 0;
    object[0x8C / 4].bits = 0;
    object[0xA0 / 4].bits = 0;
    object[0xB4 / 4].bits = 0;
    object[0xC8 / 4].bits = 0;
    object[0x30 / 4].bits = 0;
    object[0x34 / 4].bits = 0;
    object[0x38 / 4].bits = 0;
    object[0xD4 / 4].bits = 0;
    object[0xD8 / 4].bits = 0;
    object[0xDC / 4].bits = 0;
    object[0xD0 / 4].bits = auxiliaryMesh;

    height = auxiliary[0].scalar;
    object[0x84 / 4].scalar = height;
    object[0x90 / 4].scalar = height;
    object[0x98 / 4].scalar = height;
    object[0xA4 / 4].scalar = height;
    height = auxiliary[1].scalar;
    D_8012C334 = object;
    object[0xAC / 4].scalar = height;
    object[0xB8 / 4].scalar = height;
    object[0xC0 / 4].scalar = height;
    object[0xCC / 4].scalar = height;
    return object;
}
