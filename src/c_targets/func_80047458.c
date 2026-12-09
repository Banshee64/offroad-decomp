/* kmc-flags: -g */
#include "offroad_sound.h"

/* Start a sound at the music volume, if music is on. */
s32 MusicPlay(u32 id)
{
    if (gMusicEnabled != 0) {
        return SoundStart(id, gMusicStartVolume);
    }
    return 0;
}
