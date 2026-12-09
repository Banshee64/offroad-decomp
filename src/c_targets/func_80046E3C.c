/* kmc-flags: -g */
#include "offroad_sound.h"

extern SoundSlot gSoundSlots[];

/* Mark every slot as empty. */
void SoundClearSlots(void)
{
    s32 i;
    s16 none = -1;
    float one = 1.0f;

    for (i = 0; i < SOUND_NUM_SLOTS; i++) {
        gSoundSlots[i].volume = 0;
        gSoundSlots[i].flags = 0;
        gSoundSlots[i].id = none;
        gSoundSlots[i].priority = 0;
        gSoundSlots[i].unk8 = 0;
        gSoundSlots[i].priorityScale = one;
    }
}
