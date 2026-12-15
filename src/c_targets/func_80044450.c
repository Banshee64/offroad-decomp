/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#define OBJECT_REGISTER(type, name, reg) type name

extern u32 *gObjAllocObject, *gObjAllocTemplate;
extern u32 gObjAllocFailures;

/* Two empty stubs (GameMainStub is called once at boot by GameMain;
 * func_80044458 has no C caller), then ObjAllocClear. */
void GameMainStub(void) {}
void func_80044458(void) {}

/* Allocate and initialize a full model object, retaining reserved fields. */
u32 *ObjAllocClear(u32 *template)
{
    OBJECT_REGISTER(u32 *, object, "$3") = (u32 *)gObjFreeList; /* word view, see ObjAlloc */
    OBJECT_REGISTER(u32 *, result, "$2") = 0;
    OBJECT_REGISTER(u32, value, "$5");
    if (object == 0) {
        OBJECT_REGISTER(u32, failures, "$3") = gObjAllocFailures;
        failures++;
        gObjAllocFailures = failures;
        return 0;
    }
    result = (u32 *)(unsigned long)object[0];
    gObjAllocObject = object;
    gObjAllocTemplate = template;
    gObjFreeList = (SceneObject *)result;
    value = template[0];
    object[0x14 / 4] = value;
    value = template[1];
    result = object;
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
    gObjLastAlloc = (SceneObject *)result;
    result[0x54 / 4] = value;
    return result;
}
#undef OBJECT_REGISTER
