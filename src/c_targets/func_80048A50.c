/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
typedef struct {
    s32 flags;
    u32 id;
    s16 backward;
    u16 forward;
    u32 payload;
} WindowRecord;
extern u8 gSectionFlags[];
extern u32 gPlayerSectionId[], gWindowAheadEndId[], gWindowBackEndId[];
extern s32 gWindowAheadCount[], gWindowBackCount[];
extern WindowRecord *gWindowAheadEnd[], *gWindowBackEnd[];

void TrackMarkWindow(WindowRecord *center, s32 slot, s32 mode)
{
    s32 i, limit;
    WindowRecord *record;
    gPlayerSectionId[slot] = center->id;
    limit = center->forward;
    if (mode != 1) limit = 1;
    record = center;
    for (i = 0; i <= limit; i++, record++) {
        gSectionFlags[record->id] |= 2;
        if (record->flags < 0) {
            limit = i;
            break;
        }
    }
    gWindowAheadCount[slot] = limit;
    gWindowAheadEnd[slot] = center + limit;
    gWindowAheadEndId[slot] = (center + limit)->id;
    limit = center->backward;
    if (mode == 1) limit = 1;
    record = center;
    for (i = 0; i <= limit; i++, record--) {
        gSectionFlags[record->id] |= 2;
        if (record->flags & 1) {
            limit = i;
            break;
        }
    }
    gWindowBackCount[slot] = limit;
    gWindowBackEnd[slot] = center - limit;
    gWindowBackEndId[slot] = (center - limit)->id;
}
