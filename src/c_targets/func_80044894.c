/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 gObjFlagHasAnim;
extern u32 AnimStart(u32 *, u32);
extern void ObjLink(u32 *);
void ObjAdd(u32 *object)
{
    if (object[5] & gObjFlagHasAnim) {
        u32 value = object[21];
        object[22] = AnimStart(object, value);
    }
    ObjLink(object);
}
