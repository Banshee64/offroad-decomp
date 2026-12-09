/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct { u32 base, offset; } ObjectTemplateEntry;
extern ObjectTemplateEntry gObjTemplates[];
extern u32 *gObjLastAlloc;
extern volatile u32 gObjActiveList;
extern u32 gObjFlagHasAnim, gObjFlagActive;
extern u32 *ObjAlloc(void *);
extern u32 AnimStart(volatile u32 *, u32);

u32 *ObjAllocIndexed(s32 index)
{
    u32 *object = ObjAlloc((void *)(unsigned long)
        (gObjTemplates[index].offset + gObjTemplates[index].base));
    if (object != 0) object[5] = 0x10000;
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
