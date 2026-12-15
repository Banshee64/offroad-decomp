/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"

extern u32 *gObjAllocObject;
extern u32 *gObjAllocTemplate;
extern u32 gObjAllocFailures;

/* Allocate a smaller model object from its dedicated free list. Written with
 * word indexes: as SceneObject field stores (in-struct memory) GCC moves the
 * global stores past them, unlike retail. */
void *ObjAlloc(u32 *template)
{
    u32 *object = (u32 *)gObjFreeList; /* word view (see above) */
    u32 *result = 0;

    if (object == 0) {
        gObjAllocFailures++;
        return 0;
    }
    result = (u32 *)object[0];
    gObjAllocObject = object;
    gObjAllocTemplate = template;
    gObjFreeList = (SceneObject *)result;
    object[0x14 / 4] = template[0];
    template = (u32 *)template[1];
    result = object;
    object[0x00 / 4] = 0;
    object[0x0C / 4] = 0;
    object[0x04 / 4] = 0;
    object[0x08 / 4] = 0;
    object[0x10 / 4] = 0;
    object[0x58 / 4] = 0;
    object[0x5C / 4] = 255;
    gObjLastAlloc = (SceneObject *)object;
    object[0x54 / 4] = (u32)template;
    return result;
}
