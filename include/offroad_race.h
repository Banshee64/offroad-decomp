#ifndef OFFROAD_RACE_H
#define OFFROAD_RACE_H

#include "offroad_track.h"
#include "offroad_object.h"

/*
 * Race flow, input and link-play records: the per-slot link packets, pad
 * state and button maps, race times, grid tuning, truck choice tables,
 * track task lists. The section records the window code walks are
 * TrackSection (offroad_track.h).
 * The control block itself is RacerControls (offroad_racer.h): gPadControls
 * holds one per pad, and a link packet carries one.
 */

/* One link-play slot record (gLinkPackets points at four). Each machine
 * publishes its own slot (PlayerUpdateInput, LinkWaitTask) and reads the
 * others (RaceInputTask, RacerControlFromLink). */
typedef struct RaceLinkPacket {
    /* 0x00 */ s32 header; /* low nibble: slot state (3 racing, 7 waiting for
                            * the start, 5 quit, below 2 joining); bits 4-7:
                            * gGameMode; 0x100 race started, 0x200 race time
                            * up, 0x400 next radio station, 0x800 local time
                            * up; ORed with gLinkHeaderFlags */
    /* 0x04 */ u32 timeRand; /* (gRaceTimeLeft << 16) | gRandIndex */
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u32 racerFlags; /* the slot's Racer.flags */
    /* 0x10 */ RacerControls controls; /* pad controls of a human racer, else its own */
    /* 0x20 */ u32 initMask; /* gRacerInitMask; ORed into D_80092954 by the readers */
} RaceLinkPacket; /* 0x24 bytes */

/* The race-time half of timeRand, read as a halfword. */
#define LINK_PACKET_TIME(p) (*(u16 *)&(p)->timeRand)

/* One {N64 button, input bit} pair of gPadButtonRemap (PadRead). */
typedef struct RaceButtonRemap {
    /* 0x00 */ u16 source;
    /* 0x02 */ u16 destination;
} RaceButtonRemap;

/* A pad's button map (gPadButtonMaps in the race, D_8010334C otherwise):
 * each entry is the bit number of the PadRead button bound to the action. */
typedef struct RaceButtonMap {
    /* 0x00 */ u8 steer[2]; /* steering reads the stick while either is held */
    /* 0x02 */ u8 accel; /* throttle 1.0, input 0x20 */
    /* 0x03 */ u8 brake; /* brake 1.0, input 0x10000 */
    /* 0x04 */ u8 shiftUp; /* input 0x08000000: manual gear + 1 */
    /* 0x05 */ u8 shiftDown; /* input 0x10000000: manual gear - 1 */
    /* 0x06 */ u8 nitro; /* input 0x40000000: PlayerNitroButton */
    /* 0x07 */ u8 view; /* cycles gPadViewFlag 0x100000/0x200000/0x400000 */
    /* 0x08 */ u8 radio; /* input 0x20000: opens RadioOpenTask (default C-left) */
    /* 0x09 */ u8 unk9; /* input 0x20000000 */
} RaceButtonMap; /* 10 bytes */

/* A race time (gRaceTime, gFinishTime, gWinnerTime, gLastFinishTime,
 * gNewRecordTime). */
typedef struct RaceTime {
    /* 0x00 */ s32 minutes;
    /* 0x04 */ s32 seconds;
    /* 0x08 */ s32 hundredths;
} RaceTime; /* 0xC bytes */

/* One row of a track's best-times table (gBestTimeTables, ten per track). */
typedef struct RaceRecordTime {
    /* 0x00 */ s32 initials; /* (medium) three 1-based letter codes and a 0 byte in the ROM rows */
    /* 0x04 */ s32 minutes;
    /* 0x08 */ s32 seconds;
    /* 0x0C */ s32 hundredths;
    /* 0x10 */ s32 truck; /* (medium) 0-7 in the ROM rows; cf. gNewRecordTruck */
} RaceRecordTime; /* 0x14 bytes */

/* A grid slot's tuning words (gPlayerTuning). RacerApplyTuning adds them to
 * the racer: value[0] is the nitro count, [1] scales torqueScale, [2]
 * speedBonus, [3] droopRate and gripScale, [4] boost; RacerDecayTuning wears
 * [1]-[4] down after a race. RacerInitAll indexes them by racer. */
typedef struct RaceTuning {
    /* 0x00 */ u32 value[6];
} RaceTuning; /* 0x18 bytes */

/* One computer-truck choice in gAiTruckChances[track][group][3]: the truck
 * is taken when a random 0-1 value is below the cumulative chance. */
typedef struct RaceTruckChance {
    /* 0x00 */ s32 truck;
    /* 0x04 */ float chance;
} RaceTruckChance;

/* The low byte of a word truck id (gDefaultRacerTrucks), read with lbu. */
#define RACE_TRUCK_BYTE(p) (((u8 *)(p))[3])

/* A track's list of tasks to start (gTrackTaskLists, gTrackRawTaskLists). */
typedef struct RaceTaskList {
    /* 0x00 */ s32 count;
    /* 0x04 */ void (**tasks)(void);
} RaceTaskList;

/* The race-end countdowns (RaceEndCountdownTask, started by RaceInputTask
 * with 180; RaceFinishCountdownTask): frames left in the first task word. */
typedef struct RaceCountdownTask {
    GAME_TASK_HEAD
    /* 0x14 */ s32 timer;
} RaceCountdownTask;

/* HudJoinNowStep's task (started by LinkWaitTask while a link slot waits):
 * the JOIN/NOW blink timer and the player count drawn as "<n>-WAY". */
typedef struct RaceJoinTask {
    GAME_TASK_HEAD
    /* 0x14 */ s32 blink; /* counts down; JOIN/NOW shown while >= 0, re-armed to 20 below -20 */
    /* 0x18 */ s32 players;
} RaceJoinTask;

/* FrontEndMenuTask's task (overlay 5), as GameModeStartTask fills it: the
 * menu table and a flag (1 for gFrontEndMainMenu, 0 for the Controller Pak
 * menu at 8031FB20). */
typedef struct FrontEndMenuCtx {
    GAME_TASK_HEAD
    /* 0x14 */ void (*menu)(void); /* data table (declared as code by its symbol) */
    /* 0x18 */ s32 flag;
} FrontEndMenuCtx;

/* The announcer task (AnnouncerTask clears it, AnnouncerPickLine picks a
 * line from gAnnouncerEvents, AnnouncerStartLine plays it). */
typedef struct AnnouncerCtx {
    GAME_TASK_HEAD
    /* 0x14 */ s32 altIndex; /* next gAnnouncerAltLines entry (0/1) */
    /* 0x18 */ s32 voice; /* sound slot of the line playing (0: none) */
    /* 0x1C */ s32 line; /* sound id of the current line (0: none) */
    /* 0x20 */ s32 lineTicks; /* ticks since the current line was picked; some events only speak when the last line took < 60 or 180 */
    /* 0x24 */ s32 cooldown; /* counts down to 0; event 0x2000 waits for it */
} AnnouncerCtx;

/* The continue screen task: ContinueTask fills both words, ContinueStep
 * runs it. */
typedef struct ContinueCtx {
    GAME_TASK_HEAD
    /* 0x14 */ s32 creditsAtStart; /* gCredits + gExtraCredits when the task started */
    /* 0x18 */ s32 blinkTimer; /* prompt shown while >= 0; wraps from -20 to 20 */
} ContinueCtx;

/* Arcade bookkeeping left over from the cabinet. It kept operator settings
 * and audit counters in battery-backed RAM under these ids, and the N64
 * code still passes them to empty functions. The names are the labels of the
 * arcade's own adjustment and audit screens (revision 1.63), which read the
 * same ids; ARCADE_VOLUME is named from its use. Id 26 (a setting) and 174
 * (set and cleared together with AUDIT_GAME_IN_PROGRESS) have no label
 * there. */
enum ArcadeSettingId {
    ARCADE_FIRST_PLACE_FREE_RACE = 29, /* 1: winning awards a free race */
    ARCADE_DIFFICULTY = 30,
    ARCADE_START_BONUS_TIME = 31,
    ARCADE_CHECKPOINT_BONUS_TIME = 32,
    ARCADE_CONTINUE_CASH = 40, /* x $10000 */
    ARCADE_MULTI_PLAYER_FREE_RACE = 41, /* 0 off, else 1-3: for 2, 3 or 4 linked players */
    ARCADE_VOLUME = 47
};

enum ArcadeAuditId {
    AUDIT_PAID_CREDITS = 106,
    AUDIT_FREE_PLAY_CREDITS = 108,
    AUDIT_SPEED_SHOP_CREDITS = 109,
    AUDIT_NITROS_USED = 111,
    AUDIT_TOTAL_PLAYS = 117,
    AUDIT_TOTAL_STARTS = 118,
    AUDIT_TOTAL_CONTINUES = 119,
    AUDIT_EXPIRED_RACES = 120,
    AUDIT_CONTINUES_ON_EXPIRED_RACES = 121,
    AUDIT_UNLINKED_PLAYS = 124,
    AUDIT_UNLINKED_RACE_STARTS = 127,
    AUDIT_UNLINKED_RACE_CONTINUES = 128,
    AUDIT_UNLINKED_EXPIRED_RACES = 129,
    AUDIT_LINKED_FIRSTS = 130,
    AUDIT_LINKED_FIRST_PLACE_PCT = 131,
    AUDIT_LINKED_RACE_STARTS = 132,
    AUDIT_LINKED_EXPIRED_RACES = 133,
    AUDIT_LOST_LINKED_PLAYERS = 134,
    AUDIT_LOST_LINKS = 135,
    AUDIT_LINKED_PLAYS = 137, /* + 1, 2, 3: plays with 2, 3, 4 linked players */
    AUDIT_LINKED_RACE_CONTINUES = 141, /* + 1, 2, 3: the same for continues */
    AUDIT_TRUCK_SELECTED = 156, /* + truck: Mini-Metal, Toyota, Baja Buggy, Heavy-Metal, Thunder Bolt, Toyota Monster, The Punisher, The Crusher */
    AUDIT_TRUCK_WINS = 164, /* + truck */
    AUDIT_TRACK_STARTS = 180, /* track * 4 +: Mojave, El Paso, Vegas, Pikes Peak, Ol' South, Baja */
    AUDIT_TRACK_FINISHES = 181,
    AUDIT_TRACK_FIRST_PLACES = 182,
    AUDIT_TRACK_EXPIRED_RACES = 183,
    AUDIT_GAME_IN_PROGRESS = 241, /* checked after a reset */
    AUDIT_CREDITS = 245,
    AUDIT_PARTIAL_CREDITS = 246,
    AUDIT_BONUS_CREDITS = 247
};

/* Arcade and link leftovers (0x80048328-0x80048430) */
extern void ArcadeStubCount(s32 event); /* empty */
extern void ArcadeStubSet(s32 id, s32 value); /* empty */
extern void LinkStubSetState(s32 state); /* empty */
extern s32 ArcadeValueGet(s32 selector);
/* The four operator settings the N64 keeps. */
extern s32 gArcadeDifficulty, gArcadeContinueCash, gArcadeStartBonusTime, gArcadeCheckpointBonusTime;

/* Race flow, players, link play, credits, countdown and frame timing. */
extern s32 gNumPlayers; /* human players, 1 or 2 */
extern s32 gGameMode; /* 0 race, 2 attract, 4 results ... */
extern s32 gTrack; /* index of the per-track tables */
extern s32 gDemoRacer;
extern s32 gDemoSegment;
extern s32 gLinkSession;
extern s32 gLinkDisabled;
extern s32 gShifterInverted;
extern s32 gPlayerTruckPick[];
extern s32 gTrackTimeLimit;
extern u32 gAnnouncerEvents; /* event bits for the announcer */
extern u32 gPadEnableMask;
extern u32 gRaceTimeLeft; /* seconds; unsigned in the compares and the float conversion */
extern u32 gLinkHeaderFlags;
extern RaceTuning gPlayerTuning[];
extern s32 gRacerTrucks[]; /* truck of each racer */
extern s32 gDefaultRacerTrucks[];
extern u32 gGridEntryFlags[];
extern float gCarriedDifficulty;
extern u16 gNumFinished; /* racers past the line */
extern Racer *gRaceWinner;
extern u16 gNumLaps;
extern s32 gTrackStartCamPos[2];
extern s8 gRoadFeelLevel; /* rumble strength (HudDrawRace1P reads it with lb) */
extern RaceTime gRaceTime; /* the race clock */
extern RaceTime gFinishTime;
extern void (*gFrameFunc)(void); /* FrameOnePlayer or FrameTwoPlayer, run each frame */
extern void (*gFrameFuncDefault)(void);
extern volatile s32 gFrameTicksMax;
extern u32 gFrameParity; /* frame buffer / display list being built */
extern volatile s32 gMinRetraces; /* retraces to wait for before a frame ends */
extern s32 *gCoinSettings; /* coins per credit and the other arcade settings */
extern s32 gCredits;
extern s32 gExtraCredits;
extern s32 gCreditsAvail;
extern s32 gCreditsNeeded;
extern s32 gCreditsTextX;
extern s32 gCreditsTextY;
extern s32 gCreditsAuxX;
extern s32 gCreditsAuxY;
extern s32 gCreditsCountX;
extern s32 gCreditsCountY;
extern char *gCreditsPromptSuffix; /* text after the credit count */
extern char gTextCreditsToStart[];
extern s32 gContinueUnused; /* write-only: set to -1 by CreditsStartWatchTask and ContinueTask, never read */
extern s32 gAirTimeRecord;
extern void RacerApplyTuning(Racer *racer, RaceTuning *tuning);
extern void RacerDecayTuning(u32 index);
extern volatile u32 gPadInputPressed[]; /* buttons pressed this frame, per pad (2) */
extern u8 gCabinetLamps; /* arcade cabinet lamp bits; never read in C */
extern u32 gAssetSelectionSaved0; /* the Saved pair keeps the other pair across RaceResetState; nothing else reads them */
extern u32 gAssetSelection0;
extern u32 gAssetSelectionSaved1;
extern u32 gAssetSelection1;

/* Frame timing: retraces since the previous frame (the frame functions
 * copy gRetraceCount into it); moving objects, racers and timers scale
 * their steps by it. */
extern s32 gFrameTicks;

/* Race clock. */
extern s32 gRaceStarted; /* set when the countdown ends */
extern float gClockFraction; /* hundredths not yet carried into gRaceTime */
extern void ClockResetTime(s32 timeLeft);

/* Pads in the race. */
extern RaceButtonMap gPadButtonMaps[]; /* per pad */
extern volatile u32 gPadInput[]; /* per pad: this frame's action bits (PadRead) */
/* Per player: stick travel short of full lock. Volatile: PadInit stores
 * [1] and reads it back for [0]. */
extern volatile u8 gStickSatMargin[];
/* Bit 0: race input on. Volatile: retail keeps the stores after the
 * surrounding calls (PadInit, RaceStartTask). */
extern volatile u32 gRaceInputActive;

/* Link play bit masks, one bit per link slot. */
extern u32 gLinkSlotMask; /* slots taking part in the session */
extern u32 gLinkPresentMask; /* slots heard from this frame */
extern u32 gLinkInitMask; /* racer-init bits gathered from the link packets */
extern u32 gRacerInitMask; /* racers this machine has initialised (RacerInitSlot) */

#endif
