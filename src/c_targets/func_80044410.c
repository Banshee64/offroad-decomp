#include "offroad_scene.h"

/* The truck body pool: 16 RacerBody records (0xEC bytes) at gVehObjPool,
   chained through `next` onto the free list (gVehObjFreeListPtr is
   &gVehObjFreeList, used as a list head whose word 0 is `next`). */
extern RacerBody *gVehObjPool;
extern RacerBody *gVehObjFreeListPtr;

/* Build the free-record chain used by the adjacent scheduler/object pool. */
void VehObjPoolInit(void) {
    RacerBody *previous = gVehObjFreeListPtr;
    RacerBody *current = gVehObjPool;
    s32 clear = 0;
    s32 remaining = 15;

    do {
        previous->next = (SceneObject *)current;
        previous = current;
        previous->flags = clear;
        current++;
    } while (--remaining != 0);

    previous->next = (SceneObject *)current;
    current->flags = clear;
    current->next = 0;
}
