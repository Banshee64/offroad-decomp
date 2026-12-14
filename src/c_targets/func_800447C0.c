/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjTemplateEntry gObjTemplates[];
extern SceneObject *gObjLastAlloc;
extern volatile u32 gObjActiveList;
extern u32 gObjFlagHasAnim, gObjFlagActive;
extern SceneObject *ObjAlloc(ObjTemplate *);
extern u32 AnimStart(volatile u32 *, u32);

/* Allocate an object from template index (gObjTemplates base + offset), set
 * its flags word to 0x10000 and remember it in gObjLastAlloc. ObjAddActive
 * follows in this file. */
SceneObject *ObjAllocIndexed(s32 index)
{
    SceneObject *object = ObjAlloc((ObjTemplate *)
        (gObjTemplates[index].offset + gObjTemplates[index].base));
    if (object != 0) object->flags = 0x10000;
    gObjLastAlloc = object;
    return object;
}

void ObjAddActive(volatile u32 *object)
{
    volatile u32 *head;
    u32 flags;
    if (object[5] & gObjFlagHasAnim)
        object[22] = AnimStart(object, object[21]);
    flags = object[5] | gObjFlagActive;
    head = &gObjActiveList;
    object[5] = flags;
    object[0] = *head;
    object[3] = *head;
    *head = (u32)(unsigned long)object;
}
