#include "offroad_scheduler_matching.h"
typedef struct {
    s32 flags;
    u32 id;
    s16 backward;
    u16 forward;
    u32 payload;
} WindowRecord;
extern u8 D_80105DA8[];
extern u32 D_800CF60C[], D_8012C368[], D_8010389C[];
extern s32 D_801001BC[], D_801001AC[];
extern WindowRecord *D_8009713C[], *D_80103AD8[];

void func_80048A50(WindowRecord *center, s32 slot, s32 mode)
{
#ifdef OFFROAD_HOST_TEST
    WindowRecord *record;
#else
    register WindowRecord *record __asm__("$8");
#endif
    s32 i, limit;
    D_800CF60C[slot] = center->id;
    limit = center->forward;
    if (mode != 1) limit = 1;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(limit) : "0"(limit));
#endif
    record = center;
    for (i = 0; i <= limit; i++, record++) {
        D_80105DA8[record->id] |= 2;
        if (record->flags < 0) {
            limit = i;
            break;
        }
    }
    D_801001BC[slot] = limit;
    D_8009713C[slot] = center + limit;
    D_8012C368[slot] = (center + limit)->id;
    limit = center->backward;
    if (mode == 1) limit = 1;
    record = center;
    for (i = 0; i <= limit; i++, record--) {
        D_80105DA8[record->id] |= 2;
        if (record->flags & 1) {
            limit = i;
            break;
        }
    }
    D_801001AC[slot] = limit;
    D_80103AD8[slot] = center - limit;
    D_8010389C[slot] = (center - limit)->id;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
