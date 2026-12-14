/* kmc-flags: -g */
#include "offroad_race.h"
extern u8 gSectionFlags[];
extern u32 gPlayerSectionId[], gWindowAheadEndId[], gWindowBackEndId[];
extern s32 gWindowAheadCount[], gWindowBackCount[];
extern TrackSection *gWindowAheadEnd[], *gWindowBackEnd[];

/* Mark player slot's window around center with section flag 2: up to
   center->forward sections ahead (1 unless mode is 1), stopping at an ahead end
   (sign bit of flags), and center->backward behind (1 when mode is 1), stopping
   at a back end (flags bit 0). Stores the counts, end sections and ids. */
void TrackMarkWindow(TrackSection *center, s32 slot, s32 mode)
{
    s32 i, limit;
    TrackSection *record;
    gPlayerSectionId[slot] = center->id;
    limit = center->forward;
    if (mode != 1) limit = 1;
    record = center;
    for (i = 0; i <= limit; i++, record++) {
        gSectionFlags[record->id] |= 2;
        if ((s32)record->flags < 0) { /* sign bit: ahead end */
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
