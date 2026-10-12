#ifndef OFFROAD_DMA_MATCHING_H
#define OFFROAD_DMA_MATCHING_H
#include "offroad_scheduler_matching.h"
extern s32 func_80061B70(void), func_80061DA0(s32);
extern OffroadDmaRequest *func_8004E8E0(OffroadDmaRequestQueue *, OffroadDmaRequest *);
extern OffroadDmaRequest *func_8004E960(OffroadDmaRequestQueue *, OffroadDmaRequest *);
extern OffroadDmaRequest *func_8004E9E0(OffroadDmaRequestQueue *, OffroadDmaRequest *);
extern OffroadDmaRequest *func_8004EA88(OffroadDmaRequestQueue *);
extern OffroadDmaRequest *func_8004ECF8(OffroadDmaRequest *);
extern void func_8004EE74(volatile OffroadDmaRequest *);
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
