/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gSiQueue[];
extern int func_8005E500(void *);
extern int func_8005F0A0(void *, u16, u32, void *, void *);
typedef struct IoRecord { u32 unknown00, value; u16 code; u8 name[4], data[16]; } IoRecord;
int PadStartRead(void) {
    int result;
    void *queue = gSiQueue;
    result = func_8005E500(queue);
    return result;
}
int PakDeleteNote(void *a, IoRecord *record) {
    int result = func_8005F0A0(a, record->code, record->value, record->data, record->name);
    return result;
}
