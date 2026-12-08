/* ido: 5.3 */
/* section: .bss 0x8008DECC */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

/* End of the attack: start the decay to the region's decay level. Retail
 * leaves gSynthDecayEnabled at 0, so voices stay at their attack level. */
void SynthEndAttack(SynthVoice *voice)
{
    static u32 volume;
    static SeqTrack *track;

    track = &gSynthTracks[voice->track];
    if (track->soundClass == SEQ_CLASS_EFFECT) {
        volume = (u32)(voice->velocity * voice->region->volume * track->volume * gSeqEffectVolume) >> 13;
    } else {
        volume = (u32)(voice->velocity * voice->region->volume * track->volume * gSeqMusicVolume) >> 13;
    }
    volume = (voice->region->decayLevel * volume) >> 7;
    if (gSynthDecayEnabled != 0) {
        alSynSetVol(gAudioSynth, &gAudioVoices[voice->index], volume, voice->region->decayTime * 1000);
    }
    voice->attacking = 0;
}
