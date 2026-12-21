/* Sequence system configuration (0x80051030-0x800512B0).
 * One retail object: a pad word follows it. */
/* module: 0x80051030 0x800512B0 */
/* ido: 5.3 */
#include "offroad_sequencer.h"


/* Apply the fields of a configuration selected by its flags. */
void SeqSetConfig(SeqConfig *config)
{
    if (config->flags & SEQ_CONFIG_DMA_BUFFERS) {
        gAudioNumDmaBuffers = config->numDmaBuffers;
    }
    if (config->flags & SEQ_CONFIG_MAX_DMAS) {
        gAudioMaxDmas = config->maxDmas;
    }
    if (config->flags & SEQ_CONFIG_DMA_BUFFER_SIZE) {
        gAudioDmaBufferSize = config->dmaBufferSize;
    }
    if (config->flags & SEQ_CONFIG_EXTRA_SAMPLES) {
        gAudioExtraSamples = config->extraSamples;
    }
    if (config->flags & SEQ_CONFIG_DMA_LAG) {
        gAudioDmaLag = config->dmaLag;
    }
    if (config->flags & SEQ_CONFIG_VOICES) {
        gSynthMaxVoices = config->maxVoices;
    }
    if (config->flags & SEQ_CONFIG_UPDATES) {
        gSynthMaxUpdates = config->maxUpdates;
    }
    if (config->flags & SEQ_CONFIG_INSTANCES) {
        gSeqMaxInstances = config->maxInstances;
    }
    if (config->flags & SEQ_CONFIG_TRACKS) {
        gSeqMaxTracks = config->maxTracks;
    }
    if (config->flags & SEQ_CONFIG_GATES) {
        gSeqMaxGates = config->maxGates;
    }
    if (config->flags & SEQ_CONFIG_COUNTERS) {
        gSeqMaxCounters = config->maxCounters;
    }
    if (config->flags & SEQ_CONFIG_CALLBACKS) {
        gSeqMaxCallbacks = config->maxCallbacks;
    }
    if (config->flags & SEQ_CONFIG_TRACKS_PER_INSTANCE) {
        gSeqTracksPerInstance = config->tracksPerInstance;
    }
    if (config->flags & SEQ_CONFIG_STACK_DEPTH) {
        gSeqStackDepth = config->stackDepth;
    }
}

/* Return the full current configuration. */
void SeqGetConfig(SeqConfig *config)
{
    config->flags = 0;
    config->numDmaBuffers = gAudioNumDmaBuffers;
    config->maxDmas = gAudioMaxDmas;
    config->dmaBufferSize = gAudioDmaBufferSize;
    config->extraSamples = gAudioExtraSamples;
    config->dmaLag = gAudioDmaLag;
    config->maxVoices = gSynthMaxVoices;
    config->maxUpdates = gSynthMaxUpdates;
    config->maxInstances = gSeqMaxInstances;
    config->maxTracks = gSeqMaxTracks;
    config->maxGates = gSeqMaxGates;
    config->maxCounters = gSeqMaxCounters;
    config->maxCallbacks = gSeqMaxCallbacks;
    config->tracksPerInstance = gSeqTracksPerInstance;
    config->stackDepth = gSeqStackDepth;
}
