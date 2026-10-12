/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 type;
    signed char volume;
    signed char pad5[3];
    s16 pan;
    s16 padA;
    s32 unkC;
    s32 unk10;
    s32 unk14;
} Sound80047E28;

extern s32 D_80081840;
extern s32 D_800849F0;
extern s32 D_800971DC;
extern s32 func_8005451C(s32);
extern void func_80054718(s32);
extern void func_80054058(s32, s32, Sound80047E28 *);
extern void func_80054310(s32, Sound80047E28 *);

/* Silence channel+7 when both levels are zero; otherwise (if enabled) send a
   type-9 command with half of D_800971DC and a pan derived from `level`. */
void func_80047E28(u8 level, u8 other, s32 unused, s32 channel)
{
    if ((level == 0) & (other == 0)) {
        s32 voice = channel + 7;

        if (func_8005451C(voice) == 3) {
            func_80054718(voice);
        }
    } else if (D_80081840 != 0 && D_800849F0 != 0) {
        s32 voice = channel + 7;
        Sound80047E28 params;
        float pan;

        params.type = 9;
        params.volume = D_800971DC / 2;
        pan = level;
        pan -= 127.0f;
        params.pan = pan * 32.25197f;
        if (func_8005451C(voice) != 3) {
            func_80054058(12, voice, &params);
        } else {
            func_80054310(voice, &params);
        }
    }
}
