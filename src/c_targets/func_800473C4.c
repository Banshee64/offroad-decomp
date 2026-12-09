/* kmc-flags: -g */
#include "offroad_sound.h"

/* Select and play a music track; tracks wrap at MUSIC_NUM_TRACKS. */
void MusicPlayTrack(s32 track)
{
    if (track >= MUSIC_NUM_TRACKS) track -= MUSIC_NUM_TRACKS;
    gRadioTrack = track;
    MusicPlay(gMusicSounds[track]);
}
