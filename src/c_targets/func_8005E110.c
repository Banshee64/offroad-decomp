#include "offroad_types.h"

typedef struct {
    u32 origin;
    u32 y_scale;
    u32 v_start;
    u32 v_burst;
    u32 v_intr;
} OffroadViField;

typedef struct {
    u32 type;
    u32 control;
    u32 width;
    u32 burst;
    u32 v_sync;
    u32 h_sync;
    u32 leap;
    u32 h_start;
    u32 x_scale;
    u32 unknown24;
    OffroadViField field[2];
} OffroadViMode;

typedef struct {
    float factor;
    u16 offset;
    u16 pad06;
    u32 scale;
} OffroadViScale;

typedef struct {
    u16 state;
    u16 retrace_count;
    void *framebuffer;
    OffroadViMode *mode;
    u32 control;
    void *message_queue;
    void *message;
    OffroadViScale x;
    OffroadViScale y;
} OffroadViContext;

extern OffroadViContext *D_80085E10;
extern OffroadViContext *D_80085E14;
extern u32 func_80062D10(u32 address);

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
    register OffroadViMode *mode;
    register OffroadViContext *context;
    u32 origin;
    u32 h_start;
    u32 nominal_scale;
    u32 field;

    field = 0;
    context = D_80085E14;
    mode = context->mode;
    field = VI_CURRENT_REG & 1;
    origin = func_80062D10((u32)context->framebuffer) + mode->field[field].origin;
    if (context->state & 2)
        context->x.scale |= mode->x_scale & ~0xfff;
    else
        context->x.scale = mode->x_scale;
    if (context->state & 4) {
        nominal_scale = mode->field[field].y_scale & 0xfff;
        context->y.scale = context->y.factor * nominal_scale;
        context->y.scale |= mode->field[field].y_scale & ~0xfff;
    } else {
        context->y.scale = mode->field[field].y_scale;
    }
    h_start = mode->h_start;
    if (context->state & 0x20)
        h_start = 0;
    if (context->state & 0x40) {
        context->y.scale = 0;
        origin = func_80062D10((u32)context->framebuffer);
    }
    if (context->state & 0x80) {
        context->y.scale = (context->y.offset << 16) & 0x03ff0000;
        origin = func_80062D10((u32)context->framebuffer);
    }
    VI_ORIGIN_REG = origin;
    VI_WIDTH_REG = mode->width;
    VI_BURST_REG = mode->burst;
    VI_V_SYNC_REG = mode->v_sync;
    VI_H_SYNC_REG = mode->h_sync;
    VI_LEAP_REG = mode->leap;
    VI_H_START_REG = h_start;
    VI_V_START_REG = mode->field[field].v_start;
    VI_V_BURST_REG = mode->field[field].v_burst;
    VI_INTR_REG = mode->field[field].v_intr;
    VI_X_SCALE_REG = context->x.scale;
    VI_Y_SCALE_REG = context->y.scale;
    VI_CONTROL_REG = context->control;
    D_80085E14 = D_80085E10;
    D_80085E10 = context;
    *D_80085E14 = *D_80085E10;
}
