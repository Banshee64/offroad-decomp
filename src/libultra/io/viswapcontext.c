/* libultra: __osViSwapContext. One retail object (viswapcontext.o in the SDK archive). */
/* module: 0x8005E110 0x8005E400 */
/* kmc-rodata: 0x80087C70 */
#include "offroad_types.h"
#include "offroad_os.h"
#include "offroad_audio.h"

extern __OSViContext *__osViCurr;

#ifdef OFFROAD_HOST_TEST
extern volatile u32 test_vi_current, test_vi_origin, test_vi_width, test_vi_burst;
extern volatile u32 test_vi_v_sync, test_vi_h_sync, test_vi_leap, test_vi_h_start;
extern volatile u32 test_vi_v_start, test_vi_v_burst, test_vi_intr, test_vi_x_scale;
extern volatile u32 test_vi_y_scale, test_vi_control;
#define VI_CURRENT_REG test_vi_current
#define VI_ORIGIN_REG test_vi_origin
#define VI_WIDTH_REG test_vi_width
#define VI_BURST_REG test_vi_burst
#define VI_V_SYNC_REG test_vi_v_sync
#define VI_H_SYNC_REG test_vi_h_sync
#define VI_LEAP_REG test_vi_leap
#define VI_H_START_REG test_vi_h_start
#define VI_V_START_REG test_vi_v_start
#define VI_V_BURST_REG test_vi_v_burst
#define VI_INTR_REG test_vi_intr
#define VI_X_SCALE_REG test_vi_x_scale
#define VI_Y_SCALE_REG test_vi_y_scale
#define VI_CONTROL_REG test_vi_control
#else
#define VI_CURRENT_REG (*(volatile u32 *)0xA4400010)
#define VI_ORIGIN_REG (*(volatile u32 *)0xA4400004)
#define VI_WIDTH_REG (*(volatile u32 *)0xA4400008)
#define VI_BURST_REG (*(volatile u32 *)0xA4400014)
#define VI_V_SYNC_REG (*(volatile u32 *)0xA4400018)
#define VI_H_SYNC_REG (*(volatile u32 *)0xA440001C)
#define VI_LEAP_REG (*(volatile u32 *)0xA4400020)
#define VI_H_START_REG (*(volatile u32 *)0xA4400024)
#define VI_V_START_REG (*(volatile u32 *)0xA4400028)
#define VI_V_BURST_REG (*(volatile u32 *)0xA440002C)
#define VI_INTR_REG (*(volatile u32 *)0xA440000C)
#define VI_X_SCALE_REG (*(volatile u32 *)0xA4400030)
#define VI_Y_SCALE_REG (*(volatile u32 *)0xA4400034)
#define VI_CONTROL_REG (*(volatile u32 *)0xA4400000)
#endif

/* __osViSwapContext: apply the pending VI context, then exchange the buffers. */
void __osViSwapContext(void)
{
    register OSViMode *mode;
    register __OSViContext *context;
    u32 origin;
    u32 h_start;
    u32 nominal_scale;
    u32 field;

    field = 0;
    context = __osViNext;
    mode = context->modep;
    field = VI_CURRENT_REG & 1;
    origin = osVirtualToPhysical(context->framep) + mode->fldRegs[field].origin;
    if (context->state & 2)
        context->x.scale |= mode->comRegs.xScale & ~0xfff;
    else
        context->x.scale = mode->comRegs.xScale;
    if (context->state & 4) {
        nominal_scale = mode->fldRegs[field].yScale & 0xfff;
        context->y.scale = context->y.factor * nominal_scale;
        context->y.scale |= mode->fldRegs[field].yScale & ~0xfff;
    } else {
        context->y.scale = mode->fldRegs[field].yScale;
    }
    h_start = mode->comRegs.hStart;
    if (context->state & 0x20)
        h_start = 0;
    if (context->state & 0x40) {
        context->y.scale = 0;
        origin = osVirtualToPhysical(context->framep);
    }
    if (context->state & 0x80) {
        context->y.scale = (context->y.offset << 16) & 0x03ff0000;
        origin = osVirtualToPhysical(context->framep);
    }
    VI_ORIGIN_REG = origin;
    VI_WIDTH_REG = mode->comRegs.width;
    VI_BURST_REG = mode->comRegs.burst;
    VI_V_SYNC_REG = mode->comRegs.vSync;
    VI_H_SYNC_REG = mode->comRegs.hSync;
    VI_LEAP_REG = mode->comRegs.leap;
    VI_H_START_REG = h_start;
    VI_V_START_REG = mode->fldRegs[field].vStart;
    VI_V_BURST_REG = mode->fldRegs[field].vBurst;
    VI_INTR_REG = mode->fldRegs[field].vIntr;
    VI_X_SCALE_REG = context->x.scale;
    VI_Y_SCALE_REG = context->y.scale;
    VI_CONTROL_REG = context->control;
    __osViNext = __osViCurr;
    __osViCurr = context;
    *__osViNext = *__osViCurr;
}
