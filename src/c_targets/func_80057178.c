/* ido: 5.3 */
#include "offroad_sequencer.h"

typedef s32 (*SeqDecompressFunc)(u8, s32, s32, void *, s32);

extern SeqDecompressFunc D_8008B6C4;

/* Register the function SeqDecompress calls. */
void SeqSetDecompressor(SeqDecompressFunc func)
{
    D_8008B6C4 = func;
}
