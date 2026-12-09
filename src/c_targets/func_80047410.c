/* kmc-flags: -g */
#include "offroad_sound.h"

/* Play a music track even when music is off, without selecting it. */
void MusicForceTrack(s32 track)
{
    u32 *sounds;
    u8 volume;
    u32 id;

    if (track >= MUSIC_NUM_TRACKS) track -= MUSIC_NUM_TRACKS;
    sounds = gMusicSounds;
    volume = gMusicStartVolume;
    id = sounds[track];
    SoundStart(id, volume);
}
