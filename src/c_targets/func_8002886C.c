/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern s32 gSoundZoneFindKey;
extern void ObjSoundZoneTask(void);
extern int SoundZoneTaskMatch(OffroadSchedulerItem *item);
extern OffroadSchedulerItem *TaskFindIf(OffroadSchedulerCallback entry,
                                           OffroadSchedulerPredicate predicate);

/* Store key in gSoundZoneFindKey, then look up scheduler items for
   ObjSoundZoneTask with predicate SoundZoneTaskMatch. */
void SoundZoneTaskFind(s32 key)
{
    gSoundZoneFindKey = key;
    TaskFindIf(ObjSoundZoneTask, SoundZoneTaskMatch);
}
