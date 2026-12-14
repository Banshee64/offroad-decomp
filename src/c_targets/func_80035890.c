/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_racer.h"

extern Racer gRacers[];
extern s32 *gCurrentTask;
extern s32 gRaceInputActive;
extern float gTextScale;
extern s32 gNumPlayers;
extern float gFinishDifficultyStep[];
extern u8 gTextYouPlaced[];
extern u8 gTextTimeExpired[];
extern u8 gTextYouRanked[];
extern u8 gTextOverallRank[];
extern float gDifficulty;
extern float gCarriedDifficulty;
extern s32 gCountdownSprite;
extern s32 gDemoSegment;
extern s32 gTextY;
extern s32 gFrameTicks;
extern s32 gDemoRacer;
extern s32 gFinishedBeforePlayer;
extern volatile s32 gSoundStopPending;
extern s32 gPlayerRacers[]; /* selected vehicle per human player */
extern s32 gAttractTrack;
extern s32 gTextFlags;
extern s32 gQualifyMode;
extern s32 gTextX;
extern s32 gLinkSession;
extern s32 gPlayerFinished;
extern float gCountdownScale;
extern s32 D_801067D0; /* only cleared (GameStateInit) and tested == 0 here and in AiUpdateCatchUp */
extern void RaceLeaveTask(void);
extern void TextDraw(s32, s32, u8 *);
extern void TextDrawOrdinal(s32, s32, s32);
extern void TextDrawBonus(s32, s32, s32);
extern void GfxFullScreenQuad(void);
extern void TaskKillClass(s32, s32);
extern void RacerDecayTuning(s32);
extern void TaskSetNext(void *, s32);

/* Results step: while task word 8 counts down, fade the master volume,
   play sound 0x456 once and draw the single player's place, prize and
   overall link rank; then stop the sounds, kill the race tasks, decay the
   players' tuning, carry the difficulty forward and go to RaceLeaveTask. */
void RaceResultsStep(void)
{
    s32 i;

    gRaceInputActive &= ~1;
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
                TextDraw(gTextX, 0x131, gTextYouPlaced);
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
            } else if (gLinkSession == 0 || gPlayerFinished == 0) {
                gTextX = 0x100;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                TextDraw(0x100, 0x131, gTextTimeExpired);
                gTextFlags &= ~4;
            } else {
                gTextX = 0xF3;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                if (gRacers[gPlayerRacers[0]].place >= 9) {
                    gTextX = 0xE6;
                }
                TextDraw(gTextX, 0x131, gTextYouRanked);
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
            if (gLinkSession != 0 && D_801067D0 == 0) {
                gTextX = 0xF3;
                gTextScale = 0.75f;
                gTextFlags |= 4;
                gTextY += 0x1A;
                if (gFinishedBeforePlayer >= 9) {
                    gTextX = 0xE6;
                }
                TextDraw(gTextX, gTextY, gTextOverallRank);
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
        } while (gSoundStopPending != 0);
        MasterVolumeSet(gMasterVolumeTarget);
        gCountdownScale = 0.0f;
        gCountdownSprite = 0;
        GfxFullScreenQuad();
        TaskKillClass(0x800, 0x800);
        TaskKillClass(0xA00, 0xA00);
        gDemoRacer = 0;
        gLinkSession = 0;
        gDemoSegment = 0;
        gAttractTrack = 8;
        for (i = 0; i < gNumPlayers; i++) {
            RacerDecayTuning(i);
        }
        if (gNumPlayers == 1 && (gRacers[gPlayerRacers[0]].flags & 8) && D_801067D0 == 0) {
            if (gCarriedDifficulty < gDifficulty && gFinishedBeforePlayer < 4) {
                gCarriedDifficulty = gDifficulty;
            }
            if (gQualifyMode != 1) {
                gCarriedDifficulty += gFinishDifficultyStep[gFinishedBeforePlayer];
            }
            if (gCarriedDifficulty > 1.0f) {
                gCarriedDifficulty = 1.0f;
            } else if (gCarriedDifficulty < 0.0f) {
                gCarriedDifficulty = 0.0f;
            }
        }
        TaskSetNext((void *)RaceLeaveTask, 2);
    }
}
