/* Audio manager sequence-player hookup (0x80050FB0-0x80051030).
 * One retail object: a pad word follows it. */
/* module: 0x80050FB0 0x80051030 */
/* ido: 5.3 */
#include "offroad_audio.h"

extern ALPlayer gAudioSeqPlayerNode;
extern void *gAudioSeqPlayerClientData; /* the word after gAudioSeqPlayerNode; its value becomes the node's clientData (only use) */
extern s32 SeqTick(void);
extern void alSynAddPlayer(void *, ALPlayer *);

#define sSeqPlayerNode gAudioSeqPlayerNode

s32 AudioSeqPlayerHandler(void *node);

/* Register the sequencer tick as a synthesizer player. */
void AudioAddSeqPlayer(void)
{
    sSeqPlayerNode.next = 0;
    sSeqPlayerNode.handler = AudioSeqPlayerHandler;
    sSeqPlayerNode.clientData = gAudioSeqPlayerClientData;
    sSeqPlayerNode.callTime = 0;
    sSeqPlayerNode.samplesLeft = 0;
    alSynAddPlayer(gAudioSynth, &sSeqPlayerNode);
}

/* Player callback: advance the sequencer and ask again in 8333 us. */
s32 AudioSeqPlayerHandler(void *node)
{
    SeqTick();
    return 8333;
}
