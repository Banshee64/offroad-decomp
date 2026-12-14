/* kmc-flags: -g */
#include "offroad_object.h"
extern u32 gObjChildLinked[], gObjOrphanList[];

/* Move every child record whose slot and prevSlot both hold packed IDs again
   (bit 31 clear) from gObjChildLinked back to gObjOrphanList. */
void ObjChildrenUnresolve(void)
{
    SceneObject *previous = (SceneObject *)gObjChildLinked;
    SceneObject *destination = (SceneObject *)gObjOrphanList;
    SceneObject *record;
    SceneObject *next, *head;
    u32 first, second;
    while (previous->listNext != 0) {
        record = previous->listNext;
        first = record->slot;
        second = record->prevSlot;
        if ((first & 0x80000000U) || (second & 0x80000000U)) {
            previous = record;
        } else {
            next = record->listNext;
            head = destination->listNext;
            previous->listNext = next;
            record->listNext = head;
            destination->listNext = record;
        }
    }
}
