/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct PoolRecord {
    struct PoolRecord *next;
    u8 reserved[16];
    u32 flags;
    u8 tail[72];
} PoolRecord;
extern PoolRecord *gObjPool, *gObjActiveSentinel, *D_8007F7A0;
extern PoolRecord **gObjFreeListPtr;
extern u32 gObjSortEnabled, gObjActiveList, gObjDormantHead, D_80096144;
extern u32 D_80101F68, D_80103AC0, D_801067BC, gPropObjList;
extern u32 D_80102240, gTrackObjList, D_8009598C, D_800970C8, D_80103AEC;
extern u32 D_800949B8[16], gObjSlotRotMtx[16];
extern float D_8007F8F8, D_8007F8F0, D_8007F82C;
extern s32 D_8007F824;

void ObjPoolInit(void)
{
    PoolRecord **link = gObjFreeListPtr;
    PoolRecord *record = gObjPool;
    int i;
    u32 clearFlags;
    PoolRecord *active;
    float initialValue;
    i = 1599;
    clearFlags = 0;
    for (; i != 0; i--) {
        *link = record;
        link = &record->next;
        record->flags = clearFlags;
        record++;
    }
    *link = record;
    record->flags = clearFlags;
    record->next = 0;
    gObjSortEnabled = clearFlags;
    gObjActiveList = 0;
    gObjDormantHead = 0;
    D_80096144 = 0;
    D_80101F68 = 0;
    D_80103AC0 = 0;
    D_801067BC = 0;
    gPropObjList = 0;
    D_80102240 = 0;
    gTrackObjList = 0;
    D_8009598C = 0;
    D_800970C8 = 0;
    D_80103AEC = 0;
    for (i = 15; i != -1; i--) {
        gObjSlotRotMtx[i] = 0;
        D_800949B8[i] = 0;
    }
    active = gObjActiveSentinel;
    initialValue = D_8007F8F0;
    D_8007F824 = (s32)D_8007F8F8;
    D_8007F7A0 = active;
    D_8007F82C = initialValue;
}
