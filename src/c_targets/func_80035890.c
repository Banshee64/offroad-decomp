/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u32 flags;
    u8 unk4[0x60];
    s32 place;
    u8 unk68[0x2F4 - 0x68];
} Vehicle; /* 0x2F4 bytes */

extern Vehicle gRacers[];
extern s32 *gCurrentTask;
extern s32 D_8006D008;
extern float gTextScale;
extern s32 gNumPlayers;
extern float D_800875A4[];
extern u8 D_80087918[];
extern u8 D_80087924[];
extern u8 D_80087934[];
extern u8 D_80087940[];
extern float gDifficulty;
extern float D_80090408;
extern s32 gCountdownSprite;
extern s32 D_80096178;
extern s32 gTextY;
extern s32 gFrameTicks;
extern s32 D_80097128;
extern s32 gFinishedBeforePlayer;
extern volatile s32 D_800D530C;
extern s32 gPlayerRacers[]; /* selected vehicle per human player */
extern s32 D_80100124;
extern s32 gTextFlags;
extern s32 D_801001C4;
extern s32 gTextX;
extern s32 D_80105D84;
extern s32 D_80106010;
extern float gCountdownScale;
extern s32 D_801067D0;
extern u8 D_80035F70[];
extern void TextDraw(s32, s32, u8 *);
extern void TextDrawOrdinal(s32, s32, s32);
extern void TextDrawBonus(s32, s32, s32);
extern void GfxFullScreenQuad(void);
extern void TaskKillClass(s32, s32);
extern void RacerDecayTuning(s32);
extern void TaskSetNext(void *, s32);

/* Results-screen step: count down, show the finish labels, then reset when done. */
void RaceResultsStep(void)
{
    s32 i;

    D_8006D008 &= ~1;
    if (gCurrentTask[8] > 0) {
        if (gCurrentTask[8] < gMasterVolume) {
            MasterVolumeSet(gCurrentTask[8]);
        }
        gCurrentTask[8] -= gFrameTicks;
        if (gCurrentTask[8] < 0xB4 && gCurrentTask[9] == 0) {
            gCurrentTask[9] = SoundPlayInOwnSlot(0x456);
        }
        gCountdownScale += 0.1f;
        if (gCountdownScale > 1.0f) {
            gCountdownScale = 1.0f;
        }
        if (gNumPlayers == 1) {
            if (gRacers[gPlayerRacers[0]].flags & 8) {
                gTextX = 0xF3;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                if (gRacers[gPlayerRacers[0]].place >= 9) {
                    gTextX = 0xE6;
                }
                TextDraw(gTextX, 0x131, D_80087918);
                gTextScale = 1.0f;
                gTextFlags &= ~4;
                gTextY = (float)gTextY - 3.25f;
                TextDrawOrdinal(gTextX, gTextY, gRacers[gPlayerRacers[0]].place + 1);
                if (gCurrentTask[7] != 0) {
                    gTextScale = 0.75f;
                    gTextX = 0x100;
                    gTextFlags |= 4;
                    TextDrawBonus(0x100, 0x14F, gCurrentTask[7]);
                    gTextFlags &= ~4;
                }
            } else if (D_80105D84 == 0 || D_80106010 == 0) {
                gTextX = 0x100;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                TextDraw(0x100, 0x131, D_80087924);
                gTextFlags &= ~4;
            } else {
                gTextX = 0xF3;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                if (gRacers[gPlayerRacers[0]].place >= 9) {
                    gTextX = 0xE6;
                }
                TextDraw(gTextX, 0x131, D_80087934);
                gTextScale = 1.0f;
                gTextFlags &= ~4;
                gTextY = (float)gTextY - 3.25f;
                TextDrawOrdinal(gTextX, gTextY, gRacers[gPlayerRacers[0]].place + 1);
                if (gCurrentTask[7] != 0) {
                    gTextScale = 0.75f;
                    gTextX = 0x100;
                    gTextFlags |= 4;
                    TextDrawBonus(0x100, 0x14F, gCurrentTask[7]);
                    gTextFlags &= ~4;
                }
            }
            if (D_80105D84 != 0 && D_801067D0 == 0) {
                gTextX = 0xF3;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                gTextY += 0x1A;
                if (gFinishedBeforePlayer >= 9) {
                    gTextX = 0xE6;
                }
                TextDraw(gTextX, gTextY, D_80087940);
                gTextFlags &= ~4;
                gTextScale = 1.0f;
                gTextY = (float)gTextY - 3.25f;
                TextDrawOrdinal(gTextX, gTextY, gFinishedBeforePlayer + 1);
                gTextY = (float)gTextY + 3.25f;
            }
        }
        TaskSetNext((void *)gCurrentTask[1], 1);
    } else {
        for (i = 0; i < gNumPlayers; i++) {
            SoundUpdateEngine(0, 0, 0, i);
        }
        SoundStopPlayer(2);
        do {
        } while (D_800D530C != 0);
        MasterVolumeSet(gMasterVolumeTarget);
        gCountdownScale = 0.0f;
        gCountdownSprite = 0;
        GfxFullScreenQuad();
        TaskKillClass(0x800, 0x800);
        TaskKillClass(0xA00, 0xA00);
        D_80097128 = 0;
        D_80105D84 = 0;
        D_80096178 = 0;
        D_80100124 = 8;
        for (i = 0; i < gNumPlayers; i++) {
            RacerDecayTuning(i);
        }
        if (gNumPlayers == 1 && (gRacers[gPlayerRacers[0]].flags & 8) && D_801067D0 == 0) {
            if (D_80090408 < gDifficulty && gFinishedBeforePlayer < 4) {
                D_80090408 = gDifficulty;
            }
            if (D_801001C4 != 1) {
                D_80090408 += D_800875A4[gFinishedBeforePlayer];
            }
            if (D_80090408 > 1.0f) {
                D_80090408 = 1.0f;
            } else if (D_80090408 < 0.0f) {
                D_80090408 = 0.0f;
            }
        }
        TaskSetNext(D_80035F70, 2);
    }
}
