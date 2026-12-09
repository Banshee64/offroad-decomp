/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gObjChildLinked[], gObjOrphanList[];

void ObjChildrenUnresolve(void)
{
    u32 *previous = gObjChildLinked;
    u32 *destination = gObjOrphanList;
    u32 *record;
    u32 first, second, next, head;
    while (previous[1] != 0) {
        record = (u32 *)(unsigned long)previous[1];
        first = record[2];
        second = record[4];
        if ((first & 0x80000000U) || (second & 0x80000000U)) {
            previous = record;
        } else {
            next = record[1];
            head = destination[1];
            previous[1] = next;
            record[1] = head;
            destination[1] = (u32)(unsigned long)record;
        }
    }
}
