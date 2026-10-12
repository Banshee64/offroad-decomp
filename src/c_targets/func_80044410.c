#include "offroad_types.h"

typedef struct OffroadPoolRecord {
    struct OffroadPoolRecord *next;
    u8 pad04[0x10];
    s32 state;
    u8 pad18[0xD4];
} OffroadPoolRecord;

extern OffroadPoolRecord *D_8007F844;
extern OffroadPoolRecord *D_8007F854;

/* Build the free-record chain used by the adjacent scheduler/object pool. */
void func_80044410(void) {
    OffroadPoolRecord *previous = D_8007F854;
    OffroadPoolRecord *current = D_8007F844;
#ifdef OFFROAD_HOST_TEST
    s32 clear = 0;
#else
    register s32 clear __asm__("$5") = 0;
#endif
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
