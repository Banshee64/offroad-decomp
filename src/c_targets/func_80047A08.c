/* kmc-flags: -g */
/* Start-sound request. The volume byte is copied into vol before the
   enable test and the final call is written in both arms of the busy
   test; both change how long the values live and how often they are
   used, which gives retail's s5/s6 for sound and vol. Retail reads the
   definition's sound twice (lhu for the argument, lh for the -1 test),
   hence the one volatile read; busy keeps the 3 in a1 across both state
   tests. */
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
    s16 sound;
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
    s32 unk18;
    s32 unk1C;
} SoundArgs;

extern s32 D_800849F0;
extern volatile SoundChannel D_80103380[];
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
    u16 sound;
    u16 level;
    s32 n;
    s32 state;
    s32 busy;
    u8 vol;

    vol = volume;
    if (D_800849F0 != 0) {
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
        sound = ((volatile SoundDef *)def)->sound;
        if (def->sound == -1) {
            return 0;
        }
        level = (s16)D_80103380[ch].level * D_80103380[ch].scale;
        n = ch + 1;
        state = func_8005451C(n);
        busy = 3;
        if (state == busy) {
            if (def->level < level) {
                return 0;
            }
            if (D_80103380[ch].flags & 0x1000) {
                return 0;
            }
        }
        args.type = 1;
        args.volume = vol >> 1;
        D_80103380[ch].volume = vol;
        D_80103380[ch].id = id;
        D_80103380[ch].flags = def->flags;
        D_80103380[ch].level = def->level;
        D_80103380[ch].scale = 1.0f;
        if (state == busy) {
            func_80054718(n);
            func_80054058(sound, n, &args);
        } else {
            func_80054058(sound, n, &args);
        }
        return ch;
    }
    return 0;
}
