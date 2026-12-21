/* Sequence file loading (0x8005B570-0x8005C0E0).
 * One retail object: a pad word follows it. */
/* module: 0x8005B570 0x8005C0E0 */
/* ido: 5.3 */
#include "offroad_sequencer.h"

extern s32 (*gSeqLoadErrorCallback)(s32, s32);
extern s32 gSeqLoadErrorCallbackArg;
extern s32 gSeqNumSequences;
extern s32 gSeqFileRom;
extern s32 gSeqFileRefs;
extern RomFile *gSeqFile;
extern SeqPlayer *gSeqLoadPlayer;
extern s32 gSeqDataOffset;
extern s32 gSeqTableLoaded;
extern SeqFileHeader gSeqFileHeader;
extern s32 SeqReadSequence(s32, u8 *);

#define sErrorCallback gSeqLoadErrorCallback
#define sErrorCallbackArg gSeqLoadErrorCallbackArg

/* Pass an error code to the callback set by SeqLoadSetErrorCallback, if there
 * is one. */
void SeqLoadReportError(s32 error)
{
    if (sErrorCallback != 0) {
        sErrorCallback(sErrorCallbackArg, error);
    }
}

#define sErrorCallback gSeqLoadErrorCallback
#define sErrorCallbackArg gSeqLoadErrorCallbackArg

/* Set the sequence loader error callback and the first argument
 * SeqLoadReportError passes to it. */
void SeqLoadSetErrorCallback(s32 (*callback)(s32, s32), s32 arg)
{
    sErrorCallback = callback;
    sErrorCallbackArg = arg;
}

#define sNumSequences gSeqNumSequences

/* Number of sequences in the SSEQ table loaded by SeqLoadTable. */
s32 SeqGetNumSequences(void)
{
    return sNumSequences;
}

#define sNumSequences gSeqNumSequences

/* 1 if seqId is within the loaded sequence table. */
s32 SeqIsValidId(s32 seqId)
{
    if ((seqId < 0) || (seqId >= sNumSequences)) {
        return 0;
    }
    return 1;
}

#define sFileRom gSeqFileRom
#define sFileRefs gSeqFileRefs
#define sFile gSeqFile

/* Open the SSEQ file, or add a reference if it is already open. */
s32 SeqFileOpen(void)
{
    if (sFileRefs == 0) {
        sFile = RomFileOpen(sFileRom);
        if (sFile == 0) {
            SeqLoadReportError(SEQ_ERROR_OPEN);
            return 0;
        }
    }
    sFileRefs++;
    return 1;
}

#define sFileRefs gSeqFileRefs
#define sFile gSeqFile

/* Drop a reference to the SSEQ file. */
void SeqFileClose(void)
{
    if (sFileRefs == 1) {
        RomFileClose(sFile);
    }
    if (sFileRefs > 0) {
        sFileRefs--;
    }
}

#define sPlayer gSeqLoadPlayer
#define sFileRom gSeqFileRom
#define sFile gSeqFile
#define sDataOffset gSeqDataOffset
#define sTableLoaded gSeqTableLoaded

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

#define sFileHeader gSeqFileHeader
#define sPlayer gSeqLoadPlayer
#define sFileRom gSeqFileRom
#define sFile gSeqFile

/* Select an SSEQ file and return the size of its sequence table. */
s32 SeqGetTableSize(SeqPlayer *player, s32 rom)
{
    s32 result = 0;

    sFileRom = rom;
    sPlayer = player;
    if (sPlayer != 0) {
        if (SeqFileOpen() == 0) {
            SeqLoadReportError(SEQ_ERROR_OPEN);
            return 0;
        }
        if (RomFileSeek(sFile, 0, ROM_SEEK_SET) != 0) {
            SeqLoadReportError(SEQ_ERROR_SEEK);
            return 0;
        }
        if (RomFileRead(&sFileHeader, sizeof(SeqFileHeader), sFile) != sizeof(SeqFileHeader)) {
            SeqLoadReportError(SEQ_ERROR_READ);
            return 0;
        }
        result = sFileHeader.size;
        SeqFileClose();
    }
    return result;
}

#define sFileHeader gSeqFileHeader
#define sPlayer gSeqLoadPlayer
#define sFileRom gSeqFileRom
#define sNumSequences gSeqNumSequences
#define sFile gSeqFile
#define sDataOffset gSeqDataOffset
#define sTableLoaded gSeqTableLoaded

/* Load the sequence table of an SSEQ file into `table`. Returns its size. */
s32 SeqLoadTable(SeqPlayer *player, s32 rom, s32 keepOpen, void *table)
{
    s32 result;
    s32 size;
    s32 read;

    sTableLoaded = 0;
    sFileRom = rom;
    result = 0;
    sPlayer = player;
    if (sPlayer != 0) {
        if (SeqFileOpen() == 0) {
            SeqLoadReportError(SEQ_ERROR_OPEN);
            return 0;
        }
        if (RomFileSeek(sFile, 0, ROM_SEEK_SET) != 0) {
            SeqLoadReportError(SEQ_ERROR_SEEK);
            return 0;
        }
        if (RomFileRead(&sFileHeader, sizeof(SeqFileHeader), sFile) != sizeof(SeqFileHeader)) {
            SeqLoadReportError(SEQ_ERROR_READ);
            return 0;
        }
        sNumSequences = sFileHeader.numSequences;
        result = sFileHeader.size;
        sPlayer->bank->sequences = table;
        if (sFileHeader.compression == 0) {
            size = sFileHeader.size;
            read = RomFileRead(sPlayer->bank->sequences, size, sFile);
            if (size != read) {
                SeqLoadReportError(SEQ_ERROR_READ);
                return 0;
            }
            sDataOffset = sFileHeader.size + sizeof(SeqFileHeader);
        } else {
            if (SeqDecompress(sFileHeader.compression, sFileRom, sizeof(SeqFileHeader), sPlayer->bank->sequences,
                              sFileHeader.size) < 0) {
                return 0;
            }
            sDataOffset = sFileHeader.compressedSize + sizeof(SeqFileHeader);
        }
        if (keepOpen != 1) {
            SeqFileClose();
        }
        sTableLoaded = 1;
    }
    return result;
}

void SeqCloseTable(void)
{
    SeqFileClose();
    sTableLoaded = 0;
}

#define sPlayer gSeqLoadPlayer
#define sTableLoaded gSeqTableLoaded

/* Memory needed to load a sequence, or 0 if it is already loaded. */
s32 SeqGetLoadSize(s32 seqId)
{
    SeqEntry *entry;
    s32 result = 0;

    if (sTableLoaded != 0) {
        if (SeqIsValidId(seqId) == 0) {
            return 0;
        }
        entry = &sPlayer->bank->sequences[seqId];
        if (gSeqTracksPerInstance < entry->numTracks) {
            return 0;
        }
        if (entry->tracks == 0) {
            s32 size = entry->numTracks * (s32)sizeof(SeqTrackData);

            size += size & 1;
            size += size & 2;
            size += size & 4;
            result = entry->size + size;
        }
    }
    return result;
}

#define sPlayer gSeqLoadPlayer
#define sTableLoaded gSeqTableLoaded

/* Load a sequence unless it is already loaded. Returns the bytes used. */
s32 SeqLoad(s32 seqId, u8 *dst)
{
    s32 result = 0;

    if (sTableLoaded != 0) {
        if (SeqIsValidId(seqId) == 0) {
            return 0;
        }
        if (sPlayer->bank->sequences[seqId].tracks == 0) {
            result = SeqReadSequence(seqId, dst);
        }
    }
    return result;
}

#define sPlayer gSeqLoadPlayer
#define sTableLoaded gSeqTableLoaded

/* Mark a sequence unloaded; returns 1 if it was loaded. */
s32 SeqUnload(s32 seqId)
{
    s32 result = 0;

    if (sTableLoaded != 0) {
        SeqEntry *entry;

        if (SeqIsValidId(seqId) == 0) {
            return 0;
        }
        entry = &sPlayer->bank->sequences[seqId];
        if (entry->tracks != 0) {
            entry->tracks = 0;
            result = 1;
        }
    }
    return result;
}

/* Memory needed to load a list of sequences, which ends with -1. */
s32 SeqGetListLoadSize(s16 *list)
{
    s32 total = 0;
    s16 *cursor;

    if (sTableLoaded != 0) {
        if (list[0] != -1) {
            cursor = list;
            do {
                total += SeqGetLoadSize(*cursor);
            } while (*++cursor != -1);
        }
    }
    return total;
}

/* Returns the bytes used. */
s32 SeqLoadList(s16 *list, u8 *dst)
{
    s32 total = 0;
    s16 *cursor;

    if (sTableLoaded != 0) {
        if (SeqFileOpen() == 0) {
            return 0;
        }
        if (list[0] != -1) {
            cursor = list;
            do {
                total += SeqLoad(*cursor, dst + total);
            } while (*++cursor != -1);
        }
        SeqFileClose();
    }
    return total;
}

s32 SeqUnloadList(s16 *list)
{
    s16 *cursor;
    s32 result = 0;

    if (sTableLoaded != 0) {
        if (list[0] != -1) {
            cursor = list;
            do {
                SeqUnload(*cursor);
                result = 1;
            } while (*++cursor != -1);
        }
    }
    return result;
}
