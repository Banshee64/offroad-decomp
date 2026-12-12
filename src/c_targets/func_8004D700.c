/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gSiQueue[];
extern int osContStartReadData(void *);
extern int osPfsDeleteFile(void *, u16, u32, void *, void *);
typedef struct IoRecord { u32 unknown00, value; u16 code; u8 name[4], data[16]; } IoRecord;
int PadStartRead(void) {
    int result;
    void *queue = gSiQueue;
    result = osContStartReadData(queue);
    return result;
}
int PakDeleteNote(void *a, IoRecord *record) {
    int result = osPfsDeleteFile(a, record->code, record->value, record->data, record->name);
    return result;
}
