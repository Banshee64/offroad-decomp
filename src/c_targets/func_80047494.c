/* kmc-flags: -g */
#include "offroad_sound.h"

/* MusicPlay with the 0-255 volume. No callers found. */
s32 MusicPlayAtMusicVolume(u32 id)
{
    if (gMusicEnabled != 0) {
        return SoundStart(id, gMusicVolume);
    }
    return 0;
}
