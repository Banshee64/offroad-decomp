/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern SeqPlayer *D_8008DF30;
extern s32 D_8008DF34;
extern RomFile *D_8008DF48;
extern s32 D_8008DF4C;
extern s32 D_8008DF50;

#define sPlayer D_8008DF30
#define sFileRom D_8008DF34
#define sFile D_8008DF48
#define sDataOffset D_8008DF4C
#define sTableLoaded D_8008DF50

/* Read a sequence into `dst` and set up its SeqTrackData table. Returns the
 * number of bytes used. */
s32 SeqReadSequence(s32 seqId, u8 *dst)
{
    s32 i;
    s32 count;
    s32 size;
    s32 read;
    u8 *start;
    u8 *data;
    s32 offset;
    SeqEntry *entry;

    start = dst;
    if (sTableLoaded != 0) {
        if (SeqIsValidId(seqId) == 0) {
            return 0;
        }
        entry = &sPlayer->bank->sequences[seqId];
        count = entry->numTracks;
        if (gSeqTracksPerInstance < entry->numTracks) {
            return 0;
        }
        offset = entry->offset + sDataOffset;
        entry->tracks = (SeqTrackData *)dst;
        dst += entry->numTracks * (s32)sizeof(SeqTrackData);
        dst += (s32)dst & 1;
        dst += (s32)dst & 2;
        dst += (s32)dst & 4;
        data = dst;
        dst += entry->size;
        if (entry->compression == 0) {
            if (SeqFileOpen() == 0) {
                SeqLoadReportError(SEQ_ERROR_OPEN);
                return 0;
            }
            if (RomFileSeek(sFile, offset, ROM_SEEK_SET) != 0) {
                SeqLoadReportError(SEQ_ERROR_SEEK);
                return 0;
            }
            size = entry->size;
            read = RomFileRead(data, size, sFile);
            if (size != read) {
                SeqLoadReportError(SEQ_ERROR_READ);
                return 0;
            }
            SeqFileClose();
        } else if (SeqDecompress(entry->compression, sFileRom, offset, data, entry->size) < 0) {
            return 0;
        }
        for (i = 0; i < count; i++) {
            entry->tracks[i].header = (SeqTrackHeader *)data;
            data += sizeof(SeqTrackHeader);
            entry->tracks[i].labels = (s32 *)data;
            data += entry->tracks[i].header->numLabels * 4;
            entry->tracks[i].data = data;
            data += entry->tracks[i].header->dataSize;
        }
    }
    return dst - start;
}
