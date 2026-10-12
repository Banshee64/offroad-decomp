/* Parked non-matching draft (2026-10-12): asm_diff penalty 1698.
 * Remaining: frame size, s-register assignment, u16/s16 load forms. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u16 volume;
    s16 id;
    u16 flags;
    u16 level;
    u8 unk8[4];
    float scale;
} SoundChannel; /* 16 bytes */

typedef struct {
    u16 sound;
    u16 channel;
    u16 flags;
    u16 level;
} SoundDef; /* 8 bytes */

typedef struct {
    s32 type;
    u8 volume;
    u8 pad5[3];
    s32 unk8;
    s32 unkC;
    s32 unk10;
    s32 unk14;
} SoundArgs;

extern s32 D_800849F0;
extern SoundChannel D_80103380[];
extern SoundDef D_80081850[];
extern void func_80054718(s32);
extern void func_80052B18(void);
extern void func_80046E3C(void);
extern s32 func_8005451C(s32);
extern void func_80054058(s32, s32, SoundArgs *);

/* Start sound `id` (definition id / 3) on its channel at `volume` and
   return the channel. Ids from 1410 stop channel (id - 1410) / 3; id 0
   stops everything. A busy channel (state 3) is only taken over when the
   new definition's level is at least the playing one and the playing
   sound is not flagged 0x1000. */
s32 func_80047A08(u32 id, u8 volume)
{
    SoundArgs args;
    SoundDef *def;
    u32 ch;
    s32 sound;
    u32 level;
    s32 n;
    s32 state;

    if (D_800849F0 == 0) {
        return 0;
    }
    if (id >= 1410) {
        ch = (id - 1410) / 3;
        D_80103380[ch].id = -1;
        D_80103380[ch].level = 0;
        D_80103380[ch].scale = 1.0f;
        func_80054718(ch + 1);
        return 0;
    }
    if (id == 0) {
        func_80052B18();
        func_80046E3C();
        return 0;
    }
    def = &D_80081850[id / 3];
    ch = def->channel;
    sound = def->sound;
    if ((s16)def->sound == -1) {
        return 0;
    }
    level = (s16)D_80103380[ch].level * D_80103380[ch].scale;
    n = ch + 1;
    state = func_8005451C(n);
    if (state == 3) {
        if (def->level < (u16)level) {
            return 0;
        }
        if (D_80103380[ch].flags & 0x1000) {
            return 0;
        }
        args.type = 1;
    } else {
        args.type = 1;
    }
    args.volume = volume >> 1;
    D_80103380[ch].volume = volume;
    D_80103380[ch].id = id;
    D_80103380[ch].flags = def->flags;
    D_80103380[ch].level = def->level;
    D_80103380[ch].scale = 1.0f;
    if (state == 3) {
        func_80054718(n);
    }
    func_80054058(sound, n, &args);
    return ch;
}
