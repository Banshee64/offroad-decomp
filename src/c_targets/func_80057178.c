/* ido: 5.3 */
#include "offroad_sequencer.h"

typedef s32 (*SeqDecompressFunc)(u8, s32, s32, void *, s32);

extern SeqDecompressFunc gSeqDecompressor;

/* Register the function SeqDecompress calls. */
void SeqSetDecompressor(SeqDecompressFunc func)
{
    gSeqDecompressor = func;
}
