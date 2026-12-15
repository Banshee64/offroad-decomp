/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjTemplateEntry gObjTemplates[];

/* Allocate an object from template index (gObjTemplates base + offset), set
 * its flags word to 0x10000 and remember it in gObjLastAlloc. ObjAddActive
 * follows in this file. */
SceneObject *ObjAllocIndexed(s32 index)
{
    SceneObject *object = ObjAlloc((u32 *)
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
        object[22] = (u32)AnimStart((SceneObject *)object, (s32 *)object[21]); /* raw words: 21 the script, 22 the AnimState */
    flags = object[5] | gObjFlagActive;
    head = (volatile u32 *)&gObjActiveList; /* retail rereads the head word after each store */
    object[5] = flags;
    object[0] = *head;
    object[3] = *head;
    *head = (u32)(unsigned long)object;
}
