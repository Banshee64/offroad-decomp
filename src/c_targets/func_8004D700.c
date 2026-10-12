#include "offroad_scheduler_matching.h"
extern u8 D_801067D8[];
extern int func_8005E500(void *);
extern int func_8005F0A0(void *, u16, u32, void *, void *);
typedef struct IoRecord { u32 unknown00, value; u16 code; u8 name[4], data[16]; } IoRecord;
int func_8004D700(void) {
    SCHEDULER_RESULT(int, result);
#ifdef OFFROAD_HOST_TEST
    void *queue = D_801067D8;
#else
    register void *queue __asm__("$4") = D_801067D8;
#endif
#ifndef OFFROAD_HOST_TEST
    /* Retain the ROM's unused call delay slot. */
    __asm__ volatile("nop" : : "r"(queue));
#endif
    result = func_8005E500(queue);
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
int func_8004D728(void *a, IoRecord *record) {
    SCHEDULER_RESULT(int, result) = func_8005F0A0(a, record->code, record->value, record->data, record->name);
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
