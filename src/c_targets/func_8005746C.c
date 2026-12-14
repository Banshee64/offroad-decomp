/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

extern s32 D_8008B6B8; /* the word after gRomFile (8 bytes); only func_80057480 returns its address */
extern char gSeqDebugInstanceStr[128];
extern char gSeqDebugTrackStr[128];
extern char gSeqDebugVoiceStr[128];
extern char gSeqDebugReleasingStr[128];

/* Empty: ROM files need no closing. The unnamed stubs after it have no
 * callers; the SeqDebug functions fill strings with one 0/1 character per
 * instance, track or voice. */
void RomFileClose(RomFile *file)
{
}

s32 func_80057474(s32 arg0)
{
    return 1;
}

s32 *func_80057480(s32 arg0)
{
    return &D_8008B6B8;
}

s32 func_80057490(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    return 0;
}

void func_800574A8(s32 arg0)
{
}

char *SeqDebugInstances(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSeqMaxInstances > 0x7F ? 0x7F : gSeqMaxInstances;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            gSeqDebugInstanceStr[i] = player->instances[i].active ? '1' : '0';
        }
        gSeqDebugInstanceStr[n] = 0;
    }
    return gSeqDebugInstanceStr;
}

char *SeqDebugTracks(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSeqMaxTracks > 0x7F ? 0x7F : gSeqMaxTracks;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            gSeqDebugTrackStr[i] = player->tracks[i].active ? '1' : '0';
        }
        gSeqDebugTrackStr[n] = 0;
    }
    return gSeqDebugTrackStr;
}

s32 SeqDebugTrackVolume(s32 index)
{
    SeqPlayer *player = SeqGetPlayer();

    if (player != 0) {
        return player->tracks[index].volume;
    }
    return -1;
}

char *SeqDebugVoices(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSynthMaxVoices > 0x7F ? 0x7F : gSynthMaxVoices;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            gSeqDebugVoiceStr[i] = player->voices[i].active ? '1' : '0';
        }
        gSeqDebugVoiceStr[n] = 0;
    }
    return gSeqDebugVoiceStr;
}

char *SeqDebugReleasing(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSynthMaxVoices > 0x7F ? 0x7F : gSynthMaxVoices;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            gSeqDebugReleasingStr[i] = player->voices[i].releasing ? '1' : '0';
        }
        gSeqDebugReleasingStr[n] = 0;
    }
    return gSeqDebugReleasingStr;
}
