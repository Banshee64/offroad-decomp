#ifndef OFFROAD_DMA_MATCHING_H
#define OFFROAD_DMA_MATCHING_H
#include "offroad_scheduler_matching.h"
#include "offroad_os.h" /* osGetIntMask, osSetIntMask */
extern OffroadDmaRequest *func_8004E8E0(OffroadDmaRequestQueue *, OffroadDmaRequest *);
extern OffroadDmaRequest *func_8004E960(OffroadDmaRequestQueue *, OffroadDmaRequest *);
extern OffroadDmaRequest *func_8004E9E0(OffroadDmaRequestQueue *, OffroadDmaRequest *);
extern OffroadDmaRequest *func_8004EA88(OffroadDmaRequestQueue *);
extern OffroadDmaRequest *func_8004ECF8(OffroadDmaRequest *);
extern void func_8004EE74(volatile OffroadDmaRequest *);
/* ObjReleaseATask / ObjReleaseBTask: they detach the object, leave a delay
 * (128 or 256) and the object's progress here and end through ObjReleaseEnd,
 * which reads neither. The head is GAME_TASK_HEAD (offroad_object.h),
 * written out so this header stays standalone. */
typedef struct ObjReleaseCtx {
    /* 0x00 */ struct GameTask *next;
    /* 0x04 */ u32 callback;
    /* 0x08 */ u32 entry;
    /* 0x0C */ u32 classMask;
    /* 0x10 */ s32 delay;
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 wait; /* 128 or 256 */
    /* 0x1C */ s32 progress; /* the object's progress */
} ObjReleaseCtx;
/* Only the superseded drafts in src/nonmatching use these. */
#ifdef OFFROAD_HOST_TEST
#define DMA_LOCAL(type, name, reg) type name
#define DMA_KEEP(value) ((void)0)
#define DMA_NOP() ((void)0)
#else
/* Preserve KMC register allocation and retail delay-slot NOPs, not instruction bodies. */
#define DMA_LOCAL(type, name, reg) register type name __asm__(reg)
#define DMA_KEEP(value) __asm__ volatile("" : "=r"(value) : "0"(value))
#define DMA_NOP() __asm__ volatile("nop" : : : "memory")
#endif
#endif
