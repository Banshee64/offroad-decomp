/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

/* Claim a voice for a note of `track` and start it. */
void SynthStartVoice(SynthVoice *voice, SeqTrack *track, SynthRegion *region, SynthSound *sound, u8 key, u8 velocity)
{
    voice->active = 1;
    voice->releasing = 0;
    voice->attacking = 1;
    voice->track = track->id;
    voice->priority = region->priority;
    voice->key = key;
    voice->velocity = velocity;
    voice->sustained = 0;
    voice->region = region;
    voice->sound = sound;
    voice->time = *gSynthClock;
    track->numVoices++;
    gSynthPlayer->numActiveVoices++;
    SynthKeyOn(voice);
}
