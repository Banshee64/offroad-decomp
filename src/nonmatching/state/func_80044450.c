#include "offroad_types.h"
#ifdef OFFROAD_HOST_TEST
#define OBJECT_REGISTER(type, name, reg) type name
#else
#define OBJECT_REGISTER(type, name, reg) register type name __asm__(reg)
#endif

extern u32 *D_8007F834, *D_80092950, *D_800D426C, *D_8012C334;
extern u32 D_8007F9BC;

void func_80044450(void) {}
void func_80044458(void) {}

/* Allocate and initialize a full model object, retaining reserved fields. */
u32 *func_80044460(u32 *template)
{
    OBJECT_REGISTER(u32 *, object, "$3") = D_8007F834;
    OBJECT_REGISTER(u32 *, result, "$2") = 0;
    OBJECT_REGISTER(u32, value, "$5");
    if (object == 0) {
        OBJECT_REGISTER(u32, failures, "$3") = D_8007F9BC;
        failures++;
        D_8007F9BC = failures;
        return 0;
    }
    result = (u32 *)(unsigned long)object[0];
    D_80092950 = object;
    D_800D426C = template;
    D_8007F834 = result;
    value = template[0];
    __asm__ volatile("" : "=r"(value) : "0"(value));
    object[0x14 / 4] = value;
    value = template[1];
    __asm__ volatile("" : "=r"(value) : "0"(value));
    result = object;
    __asm__ volatile("" : : : "memory");
    result[0x00 / 4] = 0;
    result[0x0C / 4] = 0;
    result[0x04 / 4] = 0;
    result[0x08 / 4] = 0;
    result[0x10 / 4] = 0;
    result[0x18 / 4] = 0;
    result[0x1C / 4] = 0;
    result[0x28 / 4] = 0;
    result[0x2C / 4] = 0;
    result[0x3C / 4] = 0;
    result[0x40 / 4] = 0;
    result[0x44 / 4] = 0;
    result[0x58 / 4] = 0;
    result[0x5C / 4] = 255;
    result[0x30 / 4] = 0;
    result[0x34 / 4] = 0;
    result[0x38 / 4] = 0;
    D_8012C334 = result;
    result[0x54 / 4] = value;
    return result;
}
#undef OBJECT_REGISTER
