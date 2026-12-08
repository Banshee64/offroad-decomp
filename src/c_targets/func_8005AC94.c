/* ido: 5.3 */
/* section: .bss 0x8008DEC8 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

/* Stop a voice now. A track that has stopped is closed with its last voice. */
void SynthFreeVoice(SynthVoice *voice)
{
    static SeqTrack *track;

    alSynStopVoice(gAudioSynth, &gAudioVoices[voice->index]);
    alSynFreeVoice(gAudioSynth, &gAudioVoices[voice->index]);
    track = &gSynthTracks[voice->track];
    gSynthPlayer->numActiveVoices--;
    track->numVoices--;
    if (track->numVoices == 0 && track->stopped && !track->muted) {
        SeqNullStop(track);
    }
    voice->active = 0;
    voice->releasing = 0;
    voice->attacking = 0;
}
