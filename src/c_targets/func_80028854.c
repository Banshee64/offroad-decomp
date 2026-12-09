#include "offroad_types.h"

extern void *gSoundZoneFindKey;

int SoundZoneTaskMatch(OffroadSchedulerItem *item) {
    return gSoundZoneFindKey == (void *)item->unk1C;
}
