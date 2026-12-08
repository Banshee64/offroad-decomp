/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

extern s32 D_8008B6B8;
extern char D_8008B6D0[128];
extern char D_8008B750[128];
extern char D_8008B7D0[128];
extern char D_8008B850[128];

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
            D_8008B6D0[i] = player->instances[i].active ? '1' : '0';
        }
        D_8008B6D0[n] = 0;
    }
    return D_8008B6D0;
}

char *SeqDebugTracks(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSeqMaxTracks > 0x7F ? 0x7F : gSeqMaxTracks;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            D_8008B750[i] = player->tracks[i].active ? '1' : '0';
        }
        D_8008B750[n] = 0;
    }
    return D_8008B750;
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
            D_8008B7D0[i] = player->voices[i].active ? '1' : '0';
        }
        D_8008B7D0[n] = 0;
    }
    return D_8008B7D0;
}

char *SeqDebugReleasing(void)
{
    SeqPlayer *player = SeqGetPlayer();
    s32 n = gSynthMaxVoices > 0x7F ? 0x7F : gSynthMaxVoices;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            D_8008B850[i] = player->voices[i].releasing ? '1' : '0';
        }
        D_8008B850[n] = 0;
    }
    return D_8008B850;
}
