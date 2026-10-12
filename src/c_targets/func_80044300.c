#include "offroad_scheduler_matching.h"

typedef struct PoolRecord {
    struct PoolRecord *next;
    u8 reserved[16];
    u32 flags;
    u8 tail[72];
} PoolRecord;
extern PoolRecord *D_8007F840, *D_8007F848, *D_8007F7A0;
extern PoolRecord **D_8007F850;
extern u32 D_8007F830, D_8012C270, D_801020B0, D_80096144;
extern u32 D_80101F68, D_80103AC0, D_801067BC, D_800970B4;
extern u32 D_80102240, D_8015E68C, D_8009598C, D_800970C8, D_80103AEC;
extern u32 D_800949B8[16], D_801032F0[16];
extern float D_8007F8F8, D_8007F8F0, D_8007F82C;
extern s32 D_8007F824;

void func_80044300(void)
{
    PoolRecord **link = D_8007F850;
    PoolRecord *record = D_8007F840;
    int i;
#ifdef OFFROAD_HOST_TEST
    u32 clearFlags;
#else
    register u32 clearFlags __asm__("$7");
#endif
    PoolRecord *active;
    float initialValue;
    i = 1599;
    clearFlags = 0;
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=r"(clearFlags) : "0"(clearFlags), "r"(i), "r"(record), "r"(link));
#endif
    for (; i != 0; i--) {
        *link = record;
        link = &record->next;
        record->flags = clearFlags;
        record++;
    }
    *link = record;
    record->flags = clearFlags;
    record->next = 0;
    D_8007F830 = clearFlags;
    D_8012C270 = 0;
    D_801020B0 = 0;
    D_80096144 = 0;
    D_80101F68 = 0;
    D_80103AC0 = 0;
    D_801067BC = 0;
    D_800970B4 = 0;
    D_80102240 = 0;
    D_8015E68C = 0;
    D_8009598C = 0;
    D_800970C8 = 0;
    D_80103AEC = 0;
    for (i = 15; i != -1; i--) {
        D_801032F0[i] = 0;
        D_800949B8[i] = 0;
    }
    active = D_8007F848;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(active) : "memory");
#endif
    initialValue = D_8007F8F0;
    D_8007F824 = (s32)D_8007F8F8;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(active) : "0"(active), "m"(D_8007F824), "f"(initialValue));
#endif
    D_8007F7A0 = active;
    D_8007F82C = initialValue;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
