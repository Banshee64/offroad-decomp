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

/* One controller's state (gContPads), as osContGetReadData fills it. */
typedef struct RacePad {
    /* 0x00 */ u16 button;
    /* 0x02 */ signed char stick_x;
    /* 0x03 */ signed char stick_y;
    /* 0x04 */ u8 errnum; /* 4 or 8: no controller */
    /* 0x05 */ u8 pad5;
} RacePad; /* 6 bytes */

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

#endif
