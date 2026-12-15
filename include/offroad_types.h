#ifndef OFFROAD_TYPES_H
#define OFFROAD_TYPES_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;
typedef unsigned long long u64;
typedef signed long long s64;

typedef struct OffroadDmaRequest OffroadDmaRequest;
typedef struct OffroadProgressionRecord OffroadProgressionRecord;
typedef struct OffroadProgressionTaskState OffroadProgressionTaskState;
typedef struct OffroadSchedulerContext OffroadSchedulerContext;
typedef struct OffroadSchedulerItem OffroadSchedulerItem;
typedef void (*OffroadSchedulerCallback)(void);
typedef int (*OffroadSchedulerPredicate)(OffroadSchedulerItem *item);

struct OffroadDmaRequest {
    /* 0x00 */ OffroadDmaRequest *prev;
    /* 0x04 */ OffroadDmaRequest *next;
    /* 0x08 */ u32 romAddr;
    /* 0x0C */ void *dramAddr;
    /* 0x10 */ u32 size;
    /* 0x14 */ volatile u32 flags;
    /* 0x18 */ u32 reserved18;
};

typedef struct OffroadDmaRequestQueue {
    /* 0x00 */ OffroadDmaRequest *head;
    /* 0x04 */ OffroadDmaRequest *tail;
} OffroadDmaRequestQueue;

enum OffroadDmaRequestFlags {
    OFFROAD_DMA_READ = 0x00,
    OFFROAD_DMA_WRITE = 0x01,
    OFFROAD_DMA_DCACHE = 0x02,
    OFFROAD_DMA_ICACHE = 0x04,
    OFFROAD_DMA_HIGH_PRIORITY = 0x08,
    OFFROAD_DMA_PUSH_FRONT = 0x10,
    OFFROAD_DMA_ASYNC = 0x20,
    OFFROAD_DMA_DONE = 0x8000,
};

/* One entry of the asset ROM table (gAssetTable, set by AssetTableSet;
 * AssetLoad and AssetLoadPart DMA [romStart, romEnd) to ram or the
 * caller's destination). */
typedef struct AssetEntry {
    /* 0x00 */ u32 romStart;
    /* 0x04 */ u32 romEnd;
    /* 0x08 */ u32 ram; /* default destination */
    /* 0x0C */ u32 flags; /* bit 0: not loadable (AssetLoad returns 1) */
} AssetEntry; /* 0x10 bytes */

typedef struct OffroadOSTask {
    /* 0x00 */ u32 type;
    /* 0x04 */ u32 flags;
    /* 0x08 */ void *ucodeBoot;
    /* 0x0C */ u32 ucodeBootSize;
    /* 0x10 */ void *ucode;
    /* 0x14 */ u32 ucodeSize;
    /* 0x18 */ void *ucodeData;
    /* 0x1C */ u32 ucodeDataSize;
    /* 0x20 */ void *dramStack;
    /* 0x24 */ u32 dramStackSize;
    /* 0x28 */ void *outputBuff;
    /* 0x2C */ void *outputBuffSize;
    /* 0x30 */ void *dataPtr;
    /* 0x34 */ u32 dataSize;
    /* 0x38 */ void *yieldDataPtr;
    /* 0x3C */ u32 yieldDataSize;
} OffroadOSTask;

struct OffroadProgressionRecord {
    /* 0x00 */ s32 commandOrId;
    /* 0x04 */ u32 flags;
    /* 0x08 */ s32 upperBound;
    /* 0x0C */ s32 lowerBound;
    /* 0x10 */ s32 decrementStep;
    /* 0x14 */ s32 incrementStep;
    /* 0x18 */ s32 positiveScale;
    /* 0x1C */ s32 negativeScale;
    /* 0x20 */ s32 maxClamp;
};

struct OffroadProgressionTaskState {
    /* item+0x20 */ s32 tableIndex;
    /* item+0x24 */ s32 unk04;
    /* item+0x28 */ s32 currentHandle;
    /* item+0x2C */ s32 cachedShort;
    /* item+0x30 */ s32 computedAmount;
    /* item+0x34 */ s32 seededAmount;
    /* item+0x38 */ u8 unk18[0x28];
    /* item+0x60 */ s32 mode;
};

struct OffroadSchedulerContext {
    /* 0x00 */ void *ra;
    /* 0x04 */ void *sp;
    /* 0x08 */ void *fp;
    /* 0x0C */ void *gp;
    /* 0x10 */ u32 s0;
    /* 0x14 */ u32 s1;
    /* 0x18 */ u32 s2;
    /* 0x1C */ u32 s3;
    /* 0x20 */ u32 s4;
    /* 0x24 */ u32 s5;
    /* 0x28 */ u32 s6;
    /* 0x2C */ u32 s7;
    /* 0x30 */ double f20;
    /* 0x38 */ double f22;
    /* 0x40 */ double f24;
    /* 0x48 */ double f26;
    /* 0x50 */ double f28;
    /* 0x58 */ double f30;
};

struct OffroadSchedulerItem {
    /* 0x000 */ OffroadSchedulerItem *next;
    /* 0x004 */ OffroadSchedulerCallback callback;
    /* 0x008 */ OffroadSchedulerCallback entry;
    /* 0x00C */ u32 classMask;
    /* 0x010 */ s32 delay;
    /* 0x014 */ u32 unk14;
    /* 0x018 */ u32 unk18;
    /* 0x01C */ u32 unk1C;
    /* 0x020 */ u8 unk20[0x48];
    /* 0x068 */ OffroadSchedulerContext context;
    /* 0x0C8 */ u8 stack[0x3E8];
};

#include "offroad_names.h"

/* Scheduler (TaskInit 80043C50 .. TaskFind 8004424C). A task record starts
   with the OffroadSchedulerItem header; each kind of task keeps its own words
   after it, so the create calls return void * and callers use their own
   record type. Task records written by game code keep the callback as a u32
   word, which is what TaskSetNext takes. */
extern OffroadSchedulerItem *currentSchedulerItem; /* the running task */
extern void *TaskCreateRaw(OffroadSchedulerCallback entry, u32 mask);
extern void *TaskCreate(OffroadSchedulerCallback callback, u32 mask); /* TaskCreateRaw with TaskMain as the entry */
extern void *TaskCreateAfter(OffroadSchedulerCallback callback, u32 mask);
extern void TaskSetNext(u32 callback, s32 delay); /* delay -1 ends the task */
extern void TaskWait(s32 unused, s32 delay);
extern void TaskKill(void *task); /* any task record; 0 and the running task are ignored */
extern void TaskRestartRaw(OffroadSchedulerItem *item, OffroadSchedulerCallback entry);
extern void TaskRestart(OffroadSchedulerItem *item, OffroadSchedulerCallback callback);
extern void TaskKillClass(u32 value, u32 mask);
extern OffroadSchedulerItem *TaskFindClass(u32 value, u32 mask);
extern void *TaskFind(void *entry); /* first task running entry, or 0 */

#endif
