#include "offroad_types.h"

/* A free truck body (RacerBody, 0xEC bytes) seen as a pool link: the free
   chain runs through `next` and the object flags are cleared. */
typedef struct OffroadPoolRecord {
    struct OffroadPoolRecord *next;
    u8 pad04[0x10];
    s32 flags;
    u8 pad18[0xD4];
} OffroadPoolRecord;

extern OffroadPoolRecord *gVehObjPool;
extern OffroadPoolRecord *gVehObjFreeListPtr;

/* Build the free-record chain used by the adjacent scheduler/object pool. */
void VehObjPoolInit(void) {
    OffroadPoolRecord *previous = gVehObjFreeListPtr;
    OffroadPoolRecord *current = gVehObjPool;
    s32 clear = 0;
    s32 remaining = 15;

    do {
        previous->next = current;
        previous = current;
        previous->flags = clear;
        current = (OffroadPoolRecord *)((u8 *)current + 0xEC);
    } while (--remaining != 0);

    previous->next = current;
    current->flags = clear;
    current->next = 0;
}
