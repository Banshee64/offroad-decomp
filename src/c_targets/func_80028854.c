#include "offroad_types.h"

extern void *gSoundZoneFindKey;

/* Task-search predicate: 1 when the task's word 7 is gSoundZoneFindKey. */
int SoundZoneTaskMatch(OffroadSchedulerItem *item) {
    return gSoundZoneFindKey == (void *)item->unk1C;
}
