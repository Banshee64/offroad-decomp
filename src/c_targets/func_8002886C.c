/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_object.h"
extern void ObjSoundZoneTask(void);
extern int SoundZoneTaskMatch(OffroadSchedulerItem *item);
extern OffroadSchedulerItem *TaskFindIf(OffroadSchedulerCallback entry,
                                           OffroadSchedulerPredicate predicate);

/* Store zones in gSoundZoneFindKey, then look up scheduler items for
   ObjSoundZoneTask with predicate SoundZoneTaskMatch. */
OffroadSchedulerItem *SoundZoneTaskFind(SoundZone *zones)
{
    gSoundZoneFindKey = zones;
    return TaskFindIf(ObjSoundZoneTask, SoundZoneTaskMatch);
}
