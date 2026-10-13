/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s16 level;
    s16 id;
    u16 flags;
    u16 strength;
    u8 pad[4];
    float scale;
} RumbleSlot;

typedef struct {
    s32 mode;
    signed char strength;
    u8 pad[15];
} RumbleCmd;

typedef struct {
    s16 channel;
    s16 unk2;
    u16 flags;
    u16 strength;
} RumbleDef;

extern volatile RumbleSlot D_80103380[];
extern RumbleDef D_80081850[];
extern s32 D_80081840;
extern s32 D_800849F0;
extern s32 D_800971DC;
extern void func_80054718(s32);
extern void func_80052B18();
extern void func_80046E3C(void);
extern s32 func_80047F40(u32);
extern s32 func_80047CA4(s32, u16 *, u16 *);
extern void func_80054058(s32, s32, RumbleCmd *);

/* Start rumble effect id on a slot. vol (0-255) is scaled by the strength
   setting and scale is clamped to 1.0. Ids from 0x582 stop slot
   (id - 0x582) / 3; id 0 calls func_80052B18 and func_80046E3C. Returns the
   slot used, or 0.
   The slot table is volatile (shared with the rumble thread). */
s32 func_800476F8(u32 id, u8 vol, float scale, s32 slot)
{
    RumbleCmd cmd;
    u16 state[2];
    s32 unused[2];
    u16 amount;
    RumbleDef *def;
    u16 channel;

    vol = (u32)((float)D_800971DC * (float)vol / 255.0f);
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    if (D_80081840 == 0) {
        return 0;
    }
    if (D_800849F0 != 0) {
        if (id >= 0x582) {
            slot = (id - 0x582) / 3;
            D_80103380[slot].id = -1;
            D_80103380[slot].strength = 0;
            D_80103380[slot].scale = 1.0f;
            func_80054718(slot + 1);
            return 0;
        }
        if (id == 0) {
            func_80052B18();
            func_80046E3C();
            return 0;
        }
        def = &D_80081850[id / 3];
        /* Retail reads the channel twice (lh for the test, lhu for the copy). */
    channel = ((volatile RumbleDef *)def)->channel;
        if (def->channel == -1) {
            return 0;
        }
        if ((def->flags & 0x4000) && func_80047F40(id) != -1) {
            return 0;
        }
        amount = def->strength * scale;
        slot = func_80047CA4(slot, &state[0], &state[1]);
        if (state[1] < amount) {
            D_80103380[slot].level = vol;
            D_80103380[slot].id = id;
            D_80103380[slot].flags = def->flags;
            D_80103380[slot].strength = def->strength;
            D_80103380[slot].scale = scale;
            cmd.mode = 1;
            cmd.strength = vol >> 1;
            if (state[0] == 3) {
                func_80054718(slot + 1);
            }
            func_80054058(channel, slot + 1, &cmd);
            return slot;
        }
    }
    return 0;
}
