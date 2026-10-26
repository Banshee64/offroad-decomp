/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 D_801067D8[];
extern int func_8005E500(void *);
extern int func_8005F0A0(void *, u16, u32, void *, void *);
typedef struct IoRecord { u32 unknown00, value; u16 code; u8 name[4], data[16]; } IoRecord;
int func_8004D700(void) {
    int result;
    void *queue = D_801067D8;
    result = func_8005E500(queue);
    return result;
}
int func_8004D728(void *a, IoRecord *record) {
    int result = func_8005F0A0(a, record->code, record->value, record->data, record->name);
    return result;
}
