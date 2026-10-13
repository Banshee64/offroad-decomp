/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s16 level;
    volatile u16 enabled;
    u8 pad[12];
} RumbleSlot;

typedef struct {
    s32 mode;
    signed char strength;
    u8 pad[15];
} RumbleCmd;

extern RumbleSlot D_80103380[];
extern s32 D_800849F0;
extern s32 D_80096A40;
extern s32 D_800971DC;
extern void func_80054310(s32, RumbleCmd *);

/* Scale a rumble amount (0-255) by the port's strength setting, record it
   in the slot and send it as a command. Reusing amount for the scaled
   value keeps the signed /2 that retail emits. */
void func_80046EE0(s32 port, s32 amount)
{
    RumbleCmd cmd;

    if ((s16)D_80103380[port].enabled != -1 && D_800849F0 != 0) {
        if (port == 0) {
            amount = (u8)(u32)((float)D_80096A40 * (float)amount / 255.0f);
        } else {
            amount = (u8)(u32)((float)D_800971DC * (float)amount / 255.0f);
        }
        D_80103380[port].level = amount;
        cmd.mode = 1;
        cmd.strength = amount / 2;
        func_80054310(port + 1, &cmd);
    }
}
