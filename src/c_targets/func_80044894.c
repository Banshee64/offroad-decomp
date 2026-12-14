/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 gObjFlagHasAnim;
extern u32 AnimStart(u32 *, u32);
extern void ObjLink(u32 *);
/* Add an object to the scene: start its animation when it has one (flags &
 * gObjFlagHasAnim), then link it into the lists for its flags (ObjLink). */
void ObjAdd(u32 *object)
{
    if (object[5] & gObjFlagHasAnim) {
        u32 model = object[21];
        object[22] = AnimStart(object, model);
    }
    ObjLink(object);
}
