/* Controller Pak, controller reads, rumble and asset loading
 * (0x8004D5C0-0x8004E0F0).
 * One retail object: a pad word follows it. */
/* module: 0x8004D5C0 0x8004E0F0 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_audio.h"
#include "offroad_scheduler_matching.h"
#include "offroad_race.h"
#include "offroad_object.h"

/* Read both controllers, map the d-pad onto the stick and the stick onto the
 * d-pad bits, then translate buttons through gPadButtonRemap. */

extern RaceButtonRemap gPadButtonRemap[];
extern u32 gRumbleOn[];
extern short gRumblePriority[];
extern s16 gRumbleTime[], gRumbleOnTime[], gRumbleOffTime[];
extern s16 gRumbleOnStep[], gRumbleOffStep[], gRumbleOnRepeat[], gRumbleOffRepeat[];
extern void RumbleTask(void);
extern void TaskExit(void);

/* osPfsFindFile on a Controller Pak. */
s32 PakFindFile(OSPfs *pfs, u32 companyCode, u32 gameCode, u8 *gameName, u8 *extName, s32 *fileNo) {
    int result = osPfsFindFile(pfs, (u16)companyCode, gameCode, gameName, extName, fileNo);
    return result;
}

/* Create the SI message queue, register it for SI events, initialise the
   controllers and select two channels. */
void PadSiInit(void) {
    osCreateMesgQueue(&gSiQueue, gSiMesgs, 2);
    osSetEventMesg(5, &gSiQueue, 0);
    osContInit(&gSiQueue, &gContPattern, gContStatus);
    osContSetCh(2);
}

/* PakAllocateFile: create a 0x800-byte note (osPfsAllocateFile). PadIsConnected:
   query the controllers and return 1 if port index reports no error. */
s32 PakAllocateFile(OSPfs *pfs, u32 companyCode, u32 gameCode, u8 *gameName, u8 *extName, s32 *fileNo) {
    int result = osPfsAllocateFile(pfs, (u16)companyCode, gameCode, gameName, extName, 0x800, fileNo);
    return result;
}
int PadIsConnected(int index) {
    int result;
    osContStartQuery(&gSiQueue);
    osRecvMesg(&gSiQueue, 0, 1);
    osContGetQuery(gContStatus);
    result = gContStatus[index].errno == 0;
    return result;
}

/* PadStartRead: start a controller read on the SI queue. PakDeleteNote: delete
   the note an OSPfsState describes. */
s32 PadStartRead(void) {
    int result;
    OSMesgQueue *queue = &gSiQueue;
    result = osContStartReadData(queue);
    return result;
}
int PakDeleteNote(OSPfs *pfs, OSPfsState *record) {
    int result = osPfsDeleteFile(pfs, record->company_code, record->game_code, record->game_name, record->ext_name);
    return result;
}

/* Query the controllers and return 1 if port index has nothing in its pak slot. */
int PadHasNoPak(int index) {
    int result;
    osContStartQuery(&gSiQueue);
    osRecvMesg(&gSiQueue, 0, 1);
    osContGetQuery(gContStatus);
    result = (gContStatus[index].status & 1) ^ 1;
    return result;
}

/* Read the 16 note states of a pak (one record and one result each) and its
   free block count (0 if that fails). */
void PakReadDirectory(OSPfs *device_arg, OSPfsState *records_arg, int *results_arg, int *count_arg) {
    OSPfs *device;
    OSPfsState *records;
    int *results, *count, i;
    device = device_arg;
    count = count_arg;
    i = 0;
    results = results_arg;
    records = records_arg;
    for (; i < 16; i++) {
        *results++ = osPfsFileState(device, i, records);
        records++;
    }
    if (osPfsFreeBlocks(device, count)) *count = 0;
}

/* osPfsInit on the SI queue. */
s32 PakInit(OSPfs *pfs, u32 channel) {
    int result = osPfsInit(&gSiQueue, pfs, channel);
    return result;
}

/* osMotorInit (Rumble Pak) on the SI queue. */
s32 RumbleInit(OSPfs *pfs, u32 channel) {
    int result = osMotorInit(&gSiQueue, pfs, channel);
    return result;
}

/* osPfsRepairId on a Controller Pak. */
s32 PakRepairId(OSPfs *pfs) {
    int result = osPfsRepairId(pfs);
    return result;
}

/* Read the first 0x800 bytes of note *fileNoPtr into buffer. */
s32 PakReadNote(OSPfs *pfs, s32 *fileNoPtr, void *buffer) {
    int result = osPfsReadWriteFile(pfs, *fileNoPtr, 0, 0, 0x800, buffer);
    return result;
}

u32 PadRead(u32 *second) {
    int output[2];
    int i, j;
    osRecvMesg(&gSiQueue, 0, 1);
    osContGetReadData(gContPads);
    for (i = 0; i < 2; i++) {
        output[i] = 0;
        if (gContPads[i].errno != 8 && gContPads[i].errno != 4) {
            /* The ROM gives horizontal buttons priority over vertical buttons. */
            if (gContPads[i].button & 0x100) {
                output[i] = 0x80000;
                gContPads[i].stick_x = 80;
            } else if (gContPads[i].button & 0x200) {
                output[i] = 0x40000;
                gContPads[i].stick_x = -80;
            } else if (gContPads[i].button & 0x800) {
                output[i] = 0x10000;
                gContPads[i].stick_y = 80;
            } else if (gContPads[i].button & 0x400) {
                output[i] = 0x20000;
                gContPads[i].stick_y = -80;
            } else if (gContPads[i].stick_x >= 61) {
                /* The ROM tests 61 and 21 (and -60/-20) separately with the same effect. */
                gContPads[i].button |= 0x100;
            } else if (gContPads[i].stick_x >= 21) {
                gContPads[i].button |= 0x100;
            } else if (gContPads[i].stick_x < -60) {
                gContPads[i].button |= 0x200;
            } else if (gContPads[i].stick_x < -20) {
                gContPads[i].button |= 0x200;
            }
            if (gContPads[i].stick_y >= 21) {
                gContPads[i].button |= 0x800;
            } else if (gContPads[i].stick_y < -20) {
                gContPads[i].button |= 0x400;
            }
            for (j = 0; j < 14; j++) {
                if (gPadButtonRemap[j].source & gContPads[i].button)
                    output[i] |= gPadButtonRemap[j].destination;
            }
        }
    }
    *second = output[1];
    return output[0];
}

/* Write 0x800 bytes from buffer to the start of note *fileNoPtr. */
s32 PakWriteNote(OSPfs *pfs, s32 *fileNoPtr, void *buffer) {
    int result = osPfsReadWriteFile(pfs, *fileNoPtr, 1, 0, 0x800, buffer);
    return result;
}

/* Stop port index's rumble: re-init and stop the motor, end its RumbleTask and
   reset its priority. Without a Rumble Pak only the on flag is cleared. */
void RumbleStop(s32 index) {
    u32 id;
    if (!gRumblePresent[index]) {
        gRumbleOn[index] = 0;
    } else {
        osMotorInit(&gSiQueue, &gRumbleFs[index], index);
        osMotorStop(&gRumbleFs[index]);
        id = 0x5A000000 | ((u32)(index + 1) << 16);
        gRumbleOn[index] = 0;
        gRumblePriority[index] = -1;
        TaskKillClass(id, id);
    }
}

/* Priority-gated per-port rumble task creation (the task's player word holds
   the port for RumbleTask); all stored timing fields wrap to 16 bits. */
void RumbleStart(u32 slot, s16 priority, s16 duration, s16 on_time, u16 off_time, u16 on_delta, u16 off_delta, u16 on_repeat, u16 off_repeat)
{
    u32 tag;
    PlayerTask *task;
    if (gRumblePresent[slot] && priority >= gRumblePriority[slot] && gGameMode != 1) {
        tag = ((slot + 1) << 16) | 0x5A000000;
        TaskKillClass(tag, tag);
        task = TaskCreateRaw(RumbleTask, tag);
        if (task) {
            task->player = slot;
            gRumblePriority[slot] = priority;
            gRumbleTime[slot] = duration;
            gRumbleOnTime[slot] = on_time;
            gRumbleOffTime[slot] = off_time;
            gRumbleOnStep[slot] = on_delta;
            gRumbleOffStep[slot] = off_delta;
            gRumbleOnRepeat[slot] = on_repeat;
            gRumbleOffRepeat[slot] = off_repeat;
        }
    }
}

/* Complete both phases before checking duration; yields may change timing globals. */
/* Rumble task for the port in word 5: alternate motor on and off for the on/off
   times (each grows by its step every repeat-count pulses) until the duration
   runs out, then reset the priority and stop the motor. */
void RumbleTask(void)
{
    u32 port = TASK_CTX(u32)[5];
    s16 on_count = 0;
    s16 off_count = 0;

    while (gRumbleTime[port] > 0) {
        osMotorStart(&gRumbleFs[port]);
        gRumbleOn[port] = 1;
        TaskWait(0, gRumbleOnTime[port]);
        gRumbleTime[port] -= gRumbleOnTime[port];
        if (++on_count >= gRumbleOnRepeat[port]) {
            on_count = 0;
            gRumbleOnTime[port] += gRumbleOnStep[port];
        }
        osMotorStop(&gRumbleFs[port]);
        gRumbleOn[port] = 0;
        TaskWait(0, gRumbleOffTime[port]);
        gRumbleTime[port] -= gRumbleOffTime[port];
        if (++off_count >= gRumbleOffRepeat[port]) {
            off_count = 0;
            gRumbleOffTime[port] += gRumbleOffStep[port];
        }
    }
    gRumblePriority[port] = -1;
    osMotorInit(&gSiQueue, &gRumbleFs[port], port);
    osMotorStop(&gRumbleFs[port]);
    TaskExit();
}

/* Set the asset table and its last valid index. */
void AssetTableSet(AssetEntry *table, u32 lastIndex) {
    gAssetTable = table;
    gAssetLastIndex = lastIndex;
}

/* Table entries are AssetEntry records; flags bit zero skips the transfer. The entry
   address is an integer sum, offset first (&gAssetTable[index] changes the code). */

s32 AssetLoad(u32 index, u32 destination)
{
    AssetEntry *entry;
    u32 length;
    s32 flags;

    if (index > gAssetLastIndex) return -1;
    if (!destination) destination = gAssetTable[index].ram;
    entry = (AssetEntry *)((index << 4) + (unsigned long)gAssetTable);
    length = entry->romEnd - entry->romStart;
    flags = entry->flags & 1;
    if (flags) return flags;
    return DmaRead(entry->romStart, destination, length, 6);
}

/* Table entries are AssetEntry records; flags bit zero skips the transfer. The entry
   address is an integer sum, offset first (&gAssetTable[index] changes the code).
   The length is clamped to the entry, then rounded up to even (possibly one byte past it). */

s32 AssetLoadPart(u32 index, u32 destination, u32 length)
{
    AssetEntry *entry;
    u32 available, size, odd;
    s32 flags;

    if (index > gAssetLastIndex) return -1;
    if (!destination) destination = gAssetTable[index].ram;
    entry = (AssetEntry *)((index << 4) + (unsigned long)gAssetTable);
    available = entry->romEnd - entry->romStart;
    if (length > available) length = available;
    odd = length & 1;
    flags = entry->flags & 1;
    size = length + odd;
    if (flags) return flags;
    return DmaRead(entry->romStart, destination, size, 6);
}
