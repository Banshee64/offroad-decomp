/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    s32 minutes;
    s32 seconds;
    s32 hundredths;
} RaceTime;

typedef struct {
    u32 flags;
    s32 truck;
    u8 unk8[0x10 - 0x8];
    s32 unk10;
    u8 unk14[0x18 - 0x14];
    void *unk18;
    u8 unk1C[0x64 - 0x1C];
    s32 place;
    u8 unk68[0x2BC - 0x68];
    s32 nitroTimer;
    u8 unk2C0[0x2F4 - 0x2C0];
} Racer; /* 0x2F4 bytes */

typedef struct {
    u8 unk0[0x10];
    s32 unk10;
    s32 unk14;
} Task;

extern s32 D_8000334C;
extern s32 D_800347E8;
extern s32 D_800348B0;
extern s32 D_800362A8;
extern s32 D_80037954;
extern u32 gPadEnableMask;
extern u32 gAnnouncerEvents;
extern s32 gNumPlayers;
extern s32 gFreePlay;
extern s32 gHudBlinkTimer;
extern u16 gNumFinished;
extern RaceTime gFinishTime;
extern s32 gDemoSegment;
extern RaceTime gRaceTime;
extern s32 gRecordTrack;
extern u32 gRaceTimeLeft;
extern s32 gFinishedBeforePlayer;
extern s32 gNewRecordRank;
extern s32 gCameraModeChoice[];
extern s32 gPlayerRacers;
extern Racer *gRaceWinner;
extern s32 D_801001D0;
extern RaceTime gWinnerTime;
extern s32 gGameMode;
extern Racer gRacers[];
extern s32 gLinkSession;
extern s32 gCameraTargets[];
extern Racer *gRacersByPlace[];
extern s32 gPlayerFinished;
extern RaceTime gLastFinishTime;
extern s32 gTrack;
extern s32 gSavedCameraModes[];
extern int abs(int);
extern void RacerCheckOvertake(Racer *);
extern void ClockStopCountdown(void);
extern s32 RacerPlayerIndex(Racer *);
extern s32 ScoreBestTimeRank(void);
extern float FloatRecipSafe(float);
extern Task *TaskCreate(void *, s32);
extern s32 ArcadeValueGet(s32);
extern void ArcadeStubSet(s32, s32);
extern void ArcadeStubCount(s32);
extern void CameraForceMode4(s32);

/* Racer crossing the finish line. Skips racers already finished (flag 8);
   flag 4 just finishes. The first finisher records the race time; the racer
   is moved up the standings array gRacersByPlace to the next finishing place.
   With flag 2 (apparently the player-controlled racer) this posts the
   result, spawns the result tasks and sets gAnnouncerEvents bits from how close
   the finish was (in hundredths of a second). Flag 0x40000000 is cleared
   at the end. */
void RacerFinish(Racer *r)
{
    Task *t;
    s32 i;
    s32 n;
    s32 delay;
    float scale;

    if (r->flags & 8) {
        return;
    }
    if (!(r->flags & 2)) {
        if (!(gRacers[gPlayerRacers].flags & 8)) {
            gFinishedBeforePlayer++;
        }
    }
    if (r->flags & 4) {
        r->flags |= 8;
        r->unk18 = &D_8000334C;
        return;
    }
    if (gPlayerFinished == 0 && (r->flags & 1)) {
        gPlayerFinished = 1;
        t = TaskCreate(&D_800362A8, 0xC00);
        if (t) {
            t->unk14 = 180;
        }
    }
    RacerCheckOvertake(r);
    if (gNumFinished == 0) {
        gRaceWinner = r;
        gWinnerTime = gRaceTime;
    }
    if (gNumFinished < r->place) {
        for (n = r->place - 1; n >= gNumFinished; n--) {
            gRacersByPlace[n]->place++;
            gRacersByPlace[n + 1] = gRacersByPlace[n];
        }
        gRacersByPlace[gNumFinished] = r;
        r->place = gNumFinished;
    }
    r->flags |= 8;
    r->nitroTimer = 0;
    gNumFinished++;
    if (r->flags & 2) {
        SoundUpdateEngine(0, 0, 0, RacerPlayerIndex(r));
        SoundStopPlayer(RacerPlayerIndex(r));
        ArcadeStubCount(gTrack * 4 + 0xB5);
        gFinishTime = gRaceTime;
        gRecordTrack = gTrack;
        gNewRecordRank = ScoreBestTimeRank();
        if (gNewRecordRank != -1) {
            t = TaskCreate(&D_800347E8, 0xC01);
            if (t) {
                t->unk14 = 20;
            }
        }
        TaskCreate(&D_80037954, 0x2801)->unk10 = 2;
        ClockStopCountdown();
        gPadEnableMask &= 0xBF8DFFFF;
        if (gRaceWinner != &gRacers[gPlayerRacers]) {
            MusicPlay(6);
            n = ((gFinishTime.minutes * 60 + gFinishTime.seconds) * 100 + gFinishTime.hundredths);
            n -= ((gLastFinishTime.minutes * 60 + gLastFinishTime.seconds) * 100 + gLastFinishTime.hundredths);
            n = (n < 0) ? -n : n;
            if (n < 71) {
                if (r->place == 1) {
                    if (n < 31) {
                        gAnnouncerEvents |= 0x10;
                    } else if (n < 51) {
                        gAnnouncerEvents |= 0x20;
                    } else {
                        gAnnouncerEvents |= 0x40;
                    }
                } else {
                    gAnnouncerEvents |= 0x40;
                }
            }
        } else {
            gAnnouncerEvents |= 0x400;
            MusicPlay(3);
            delay = 20;
            gHudBlinkTimer = delay;
            ArcadeStubCount(gTrack * 4 + 0xB6);
            ArcadeStubCount(r->truck + 0xA4);
            if (gLinkSession != 0) {
                n = ArcadeValueGet(0x82) + 1;
                ArcadeStubSet(0x82, n);
                scale = n * 100.0f;
                ArcadeStubSet(0x83, (s32)(scale * FloatRecipSafe(ArcadeValueGet(0x89))));
                n = ArcadeValueGet(0x29);
                if (gFreePlay == 0 && n != 0 && gLinkSession >= n) {
                    D_801001D0 = 1;
                    t = TaskCreate(&D_800348B0, 0xC01);
                    if (t) {
                        t->unk14 = delay;
                    }
                }
            }
        }
    } else if (gRaceWinner == &gRacers[gPlayerRacers] && r->place == 1) {
        n = ((gRaceTime.minutes * 60 + gRaceTime.seconds) * 100 + gRaceTime.hundredths);
        n -= ((gFinishTime.minutes * 60 + gFinishTime.seconds) * 100 + gFinishTime.hundredths);
        if (n < 31) {
            gAnnouncerEvents |= 0x10;
        } else if (n < 60) {
            gAnnouncerEvents |= 0x20;
        }
    }
    r->unk18 = &D_8000334C;
    r->flags &= ~0x40000000;
    for (i = 0; i < gNumPlayers; i++) {
        if (r->unk10 == gCameraTargets[i]) {
            gSavedCameraModes[i] = gCameraModeChoice[i];
            CameraForceMode4(i);
        }
    }
    if (gGameMode == 1) {
        gDemoSegment = 0;
        if (r->unk10 == gCameraTargets[0] && gRaceTimeLeft >= 4) {
            gRaceTimeLeft = 3;
        }
    }
    gLastFinishTime = gRaceTime;
}
