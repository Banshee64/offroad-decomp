#include "offroad_types.h"

typedef struct OffroadPoolRecord {
    struct OffroadPoolRecord *next;
    u8 pad04[0x10];
    s32 state;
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
        previous->state = clear;
        current = (OffroadPoolRecord *)((u8 *)current + 0xEC);
    } while (--remaining != 0);

    previous->next = current;
    current->state = clear;
    current->next = 0;
}
