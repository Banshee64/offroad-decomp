/* ido: 5.3 */
/* section: .bss 0x8008DAE0 */
/* OFFROAD_TRAILING_ZERO_PADDING */
/*
 * Sequence player object (0x80057DB0-0x80059600, one IDO 5.3 source file):
 * command stubs, the variable-length quantity helpers, the per-opcode track
 * handlers and the per-frame track update. It must stay one translation
 * unit: IDO -O2 knows func_80057E30 does not touch the update loop's
 * function-local statics, so 8005925C keeps them in registers across calls.
 */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;

/* Sequence track (0x50 bytes; array at D_80084C78). */
typedef struct Track {
    u32 active : 1;
    u32 b30 : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 looping : 1;
    u32 b26 : 1;
    u32 next : 1;
    u32 b24 : 1;
    u8 id;
    u8 channel;
    u8 unk3;
    s16 unk4;
    s16 unk6;
    s32 delta;
    u8 unkC;
    u8 unkD;
    u8 unkE;
    u8 unkF;
    u8 type;
    u8 unk11[3];
    s16 unk14;
    s16 unk16;
    s16 npatterns;
    u8 unk1A[2];
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    u32 unk28;
    s32 unk2C;
    u8 *base;
    u8 *cmd;
    s32 *patterns;
    u8 unk3C[4];
    u8 **stack;
    u8 unk44[0xC];
} Track;

/* Per-channel state (0x18 bytes; array at D_80084C7C). */
typedef struct {
    u32 active : 1;
    u32 rest : 7;
    u8 playing;
    s16 slot;
    u8 notes;
    u8 refs;
    u8 unk6[6];
    u8 *ids;
    u8 *loops;
    u8 *repeats;
} Channel;

typedef struct {
    s16 count;
    u8 unk2[0xE];
} Slot;

typedef struct {
    u8 unk0[0x20];
    Slot *slots;
} Bank;

typedef struct {
    u8 active;
    u8 id;
    s16 value;
    void (*fn)(u8, s16);
} Hook;

typedef struct {
    u8 unk0[4];
    u8 channels_on;
    u8 notes;
    u8 unk6[3];
    u8 nhooks;
    u8 nids;
    u8 unkB;
    Bank *bank;
    Hook *hooks;
    u8 unk14[4];
    Channel *channels;
    Track *tracks;
} Player;

/* Per-type track handler tables; entry n handles sequence opcode n. */
typedef void (*TrackHandler)(Track *);
extern TrackHandler *D_80084AC0[];
extern u8 D_80084B0F;
extern u8 D_80084B13;
extern u8 D_80084B17;
extern u8 D_80084B90[];
extern u8 D_80084C74;
extern Track *D_80084C78;
extern s32 D_80084B08;
extern TrackHandler D_80084C2C[];
extern s32 func_80051358(void);
extern s32 func_8005137C(s32);
extern Channel *D_80084C7C;
extern Player *D_80084C80;
extern s16 func_8005728C(void);
extern s32 func_80057294(s16, s16, s16);

/* Sequence command bytes. */
typedef struct {
    u8 op;
    u8 arg1;
    u8 arg2;
    u8 arg3;
    u8 arg4;
} SeqCmd;

#define CMD(t) ((SeqCmd *)(t)->cmd)
#define CMD16(p, i) ((p)[(i) + 1] << 8 | (p)[i])

void func_80057DB0(s32 handle, s32 arg1, s32 arg2)
{
    func_8005137C(handle);
}

void func_80057DD4(s32 arg0, s32 arg1)
{
    func_80051358();
}

void func_80057DF8(s32 handle, s32 arg1, s32 arg2)
{
    if (func_8005137C(handle) != 0) {
        func_8005137C(arg1);
    }
}

/* Read a MIDI-style variable-length quantity. */
u8 *func_80057E30(u8 *p, s32 *out)
{
    static s32 value;
    static u8 c;

    value = *p++;
    if (value & 0x80) {
        value &= 0x7F;
        do {
            c = *p;
            value = (c & 0x7F) + (value << 7);
            p++;
        } while (c & 0x80);
    }
    *out = value;
    return p;
}

/* Write a variable-length quantity. */
u8 *func_80057E84(u8 *p, u32 value)
{
    u8 *q;
    u8 buf[8];

    buf[0] = value & 0x7F;
    q = &buf[1];
    value >>= 7;
    while (value != 0) {
        *q = (value & 0x7F) | 0x80; value >>= 7;
        q++;
    }
    q--;
    for (;;) {
        *p++ = *q;
        if (!(*q & 0x80)) {
            break;
        }
        q--;
    }
    return p;
}

/* Length of a value written as a variable-length quantity. */
u8 func_80057EF4(u32 value)
{
    u8 *p;
    u8 *q;
    u8 buf[4];
    u8 out[16];

    p = out;

    buf[0] = value & 0x7F;
    q = &buf[1];
    value >>= 7;
    while (value != 0) {
        *q = (value & 0x7F) | 0x80; value >>= 7;
        q++;
    }
    q--;
    for (;;) {
        *p++ = *q;
        if (!(*q & 0x80)) {
            break;
        }
        q--;
    }
    return p - out;
}

void func_80057F74(Player *player)
{
    D_80084C80 = player;
    D_80084C78 = D_80084C80->tracks;
    D_80084C7C = D_80084C80->channels;
    D_80084C74 = D_80084B08;
}

void func_80057FAC(s32 arg0)
{
}

void func_80057FB4(s32 arg0)
{
}

void func_80057FBC(s32 arg0)
{
}

void func_80057FC4(s32 arg0)
{
}


void func_80057FCC(Track *note)
{
    static Channel *chan;
    static u8 *id;
    static s32 i;

    chan = &D_80084C80->channels[note->channel];
    if (!note->b28) {
        note->b28 = 1;
        if (--chan->refs == 0) {
            chan->playing = 0;
        }
    }
    if (!note->b29) {
        i = D_80084C80->nids;
        id = chan->ids;
        while (i--) {
            if (*id == note->id) {
                *id++ = 0xFF;
                break;
            }
            id++;
        }
        note->active = 0;
        D_80084C80->notes--;
        if (--chan->notes == 0) {
            chan->active = 0;
            D_80084C80->channels_on--;
        }
    }
    note->looping = 0;
}

void func_80058148(Track *track)
{
}

void func_80058150(Track *track)
{
    static u8 value;

    track->unk4 = value = CMD16(track->cmd, 1);
}

void func_80058178(Track *track)
{
}

void func_80058180(Track *track)
{
    static s16 value;

    track->unk6 = value = CMD16(track->cmd, 1);
}

void func_800581A4(Track *track)
{
}

void func_800581AC(Track *track)
{
}

void func_800581B4(Track *track)
{
    static u8 value;

    track->unkD = value = track->cmd[1];
}

void func_800581D0(Track *track)
{
    static u8 value;

    track->unkE = value = track->cmd[1];
}

void func_800581EC(Track *track)
{
}

void func_800581F4(Track *track)
{
}

void func_800581FC(Track *track)
{
}

void func_80058204(Track *track)
{
}

void func_8005820C(Track *track)
{
}

void func_80058214(Track *track)
{
    static u8 i;
    static u8 n;
    static Hook *hook;

    n = D_80084C80->nhooks;
    if (n != 0) {
        hook = D_80084C80->hooks;
        i = D_80084B17;
        while (i--) {
            if (hook->active) {
                if (hook->id == CMD(track)->arg1) {
                    hook->value = CMD16(track->cmd, 2);
                    hook->fn(hook->id, hook->value);
                    return;
                }
                if (--n == 0) {
                    break;
                }
            }
            hook++;
        }
    }
}

void func_80058338(Track *track)
{
    static s16 pattern;
    static u8 *dst;
    static u8 *counter;

    counter = &(track->channel + D_80084C7C)->loops[CMD(track)->arg1];
    if (*counter != 0) {
        if (*counter == 0xFF) {
            *counter = CMD(track)->arg2;
        }
        pattern = CMD16(track->cmd, 3);
        if (pattern >= 0 && pattern < track->npatterns) {
            dst = (u8 *)track->patterns[pattern];
            dst += (u32)track->base;
            track->cmd = dst;
            track->delta = 0;
            track->next = 1;
        }
    }
}

void func_80058418(Track *track)
{
    static s16 pattern;
    static u8 *dst;
    static u8 *counter;

    counter = &(track->channel + D_80084C7C)->repeats[CMD(track)->arg1];
    if (*counter != 0) {
        if (*counter == 0xFF) {
            *counter = CMD(track)->arg2;
        } else {
            (*counter)--;
        }
        pattern = CMD16(track->cmd, 3);
        if (pattern >= 0 && pattern < track->npatterns) {
            dst = (u8 *)track->patterns[pattern];
            dst += (u32)track->base;
            track->cmd = dst;
            track->delta = 0;
            track->next = 1;
        }
    }
}

void func_80058504(Track *track)
{
    static u8 i;
    static u8 *counter;
    u8 which;

    which = track->cmd[1];
    if (which == 0xFF) {
        counter = (track->channel + D_80084C7C)->loops;
        i = D_80084B0F;
        while (i--) {
            *counter++ = 0xFF;
        }
    } else {
        counter = &(track->channel + D_80084C7C)->loops[which];
        *counter = 0xFF;
    }
}

void func_800585D0(Track *track)
{
    static u8 i;
    static u8 *counter;
    u8 which;

    which = track->cmd[1];
    if (which == 0xFF) {
        counter = (track->channel + D_80084C7C)->repeats;
        i = D_80084B13;
        while (i--) {
            *counter++ = 0xFF;
        }
    } else {
        counter = &(track->channel + D_80084C7C)->repeats[which];
        *counter = 0xFF;
    }
}

void func_8005869C(Track *track)
{
    static u8 *counter;

    counter = &(track->channel + D_80084C7C)->repeats[CMD(track)->arg1];
    *counter = CMD(track)->arg2;
}

void func_800586DC(Track *track)
{
    static s16 i;
    static u8 n;
    static u8 *id;
    static Track *other;
    static Channel *chan;

    chan = track->channel + D_80084C7C;
    i = D_80084C80->bank->slots[chan->slot].count;
    n = chan->notes;
    id = chan->ids;
    while (i--) {
        if (*id != 0xFF) {
            other = &D_80084C78[*id];
            other->unk16 = CMD16(track->cmd, 1);
            other->unk1C = func_80057294(func_8005728C(), other->unk14, other->unk16);
            if (--n == 0) {
                break;
            }
        }
        id++;
    }
}

void func_80058878(Track *track)
{
    static s16 pattern;
    static s16 i;
    static u8 *dst;
    static u8 n;
    static u8 *id;
    static Track *other;
    static Channel *chan;

    pattern = CMD16(track->cmd, 1);
    if (pattern >= 0 && pattern < track->npatterns) {
        chan = track->channel + D_80084C7C;
        i = D_80084C80->bank->slots[chan->slot].count;
        n = chan->notes;
        id = chan->ids;
        while (i--) {
            if (*id != 0xFF) {
                other = &D_80084C78[*id];
                *other->stack = other->cmd + D_80084B90[0x1A];
                other->stack++;
                dst = (u8 *)other->patterns[pattern];
                dst += (u32)other->base;
                other->cmd = dst;
                other->delta = 0;
                other->next = 1;
                if (--n == 0) {
                    return;
                }
            }
            id++;
        }
    }
}

void func_80058A30(Track *track)
{
    static s16 pattern;
    static s16 i;
    static u8 *dst;
    static u8 n;
    static u8 *id;
    static Track *other;
    static Channel *chan;

    pattern = CMD16(track->cmd, 1);
    if (pattern >= 0 && pattern < track->npatterns) {
        chan = track->channel + D_80084C7C;
        i = D_80084C80->bank->slots[chan->slot].count;
        n = chan->notes;
        id = chan->ids;
        while (i--) {
            if (*id != 0xFF) {
                other = &D_80084C78[*id];
                dst = (u8 *)other->patterns[pattern];
                dst += (u32)other->base;
                other->cmd = dst;
                other->delta = 0;
                other->next = 1;
                if (--n == 0) {
                    return;
                }
            }
            id++;
        }
    }
}

void func_80058BC0(Track *track)
{
    static s16 i;
    static u8 n;
    static u8 *id;
    static Track *other;
    static Channel *chan;

    chan = track->channel + D_80084C7C;
    i = D_80084C80->bank->slots[chan->slot].count;
    n = chan->notes;
    id = chan->ids;
    while (i--) {
        if (*id != 0xFF) {
            other = &D_80084C78[*id];
            other->stack--;
            other->cmd = *other->stack;
            other->delta = 0;
            other->next = 1;
            if (--n == 0) {
                return;
            }
        }
        id++;
    }
}

void func_80058CF8(Track *track)
{
    static Channel *chan;
    static Track *other;
    static u8 *id;
    static s32 n;
    static s32 i;

    if (!track->b29) {
        chan = &D_80084C80->channels[track->channel];
        n = chan->notes;
        i = D_80084C80->nids;
        id = chan->ids;
        while (i--) {
            if (*id != 0xFF) {
                other = &D_80084C78[*id];
                D_80084AC0[other->type][5](other);
                if (--n == 0) {
                    return;
                }
            }
            id++;
        }
    } else {
        chan = &D_80084C80->channels[track->channel];
        n = chan->notes;
        i = D_80084C80->nids;
        id = chan->ids;
        while (i--) {
            if (*id != 0xFF) {
                other = &D_80084C78[*id];
                D_80084AC0[other->type][5](other);
                if (--n == 0) {
                    break;
                }
            }
            id++;
        }
        track->next = 1;
    }
}

void func_80058F88(Track *track)
{
    track->unk16 = CMD16(track->cmd, 1);
    track->unk1C = func_80057294(func_8005728C(), track->unk14, track->unk16);
}

void func_80058FEC(Track *track)
{
    s16 pattern = CMD16(track->cmd, 1);
    u8 *cmd;

    if (pattern >= 0 && pattern < track->npatterns) {
        *track->stack = track->cmd + D_80084B90[0x1A];
        track->stack++;
        cmd = (u8 *)track->patterns[pattern];
        cmd += (u32)track->base;
        track->cmd = cmd;
        track->delta = 0;
        track->next = 1;
    }
}

void func_80059074(Track *track)
{
    s16 pattern = CMD16(track->cmd, 1);
    u8 *cmd;

    if (pattern >= 0 && pattern < track->npatterns) {
        cmd = (u8 *)track->patterns[pattern];
        cmd += (u32)track->base;
        track->cmd = cmd;
        track->delta = 0;
        track->next = 1;
    }
}

void func_800590E0(Track *track)
{
    track->stack--;
    track->cmd = *track->stack;
    track->cmd = func_80057E30(track->cmd, &track->delta);
    track->delta = 0;
    track->next = 1;
}

void func_8005913C(Track *track)
{
    if (!track->b29) {
        if (track->b26 && track->unk28 >= 0x10) {
            track->next = 1;
            track->cmd = track->base;
            track->cmd = func_80057E30(track->cmd, &track->delta);
            return;
        }
        D_80084AC0[track->type][5](track);
    } else {
        if (track->b26 && track->unk28 >= 0x10) {
            track->next = 1;
            track->cmd = track->base;
            track->cmd = func_80057E30(track->cmd, &track->delta);
            return;
        }
        D_80084AC0[track->type][5](track);
        track->next = 1;
    }
}

void func_80059254(Track *track)
{
}

void func_8005925C(void)
{
    static Track *track;
    static u8 left;
    static s32 i;
    static s32 c;
    u32 frac;

    if ((left = D_80084C80->notes) != 0) {
        for (i = D_80084C74, track = D_80084C78; i--; track++) {
            if (!track->active) {
                continue;
            }
            if (!track->b28) {
                track->unk20 += track->unk1C;
                frac = (u32)track->unk20 >> 16;
                track->unk28 += frac;
                track->unk24 += frac;
                track->unk20 &= 0xFFFF;
                if (track->looping && (u32)track->unk28 >= (u32)track->unk2C) {
                    D_80084AC0[track->type][5](track);
                } else {
                    while ((u32)track->unk24 >= (u32)track->delta && track->active && !track->b28) {
                        track->unk24 -= track->delta;
                        c = *track->cmd;
                        if (c >= 7 && c < 0x13) {
                            D_80084AC0[track->type][c](track);
                            track->cmd = func_80057E30(track->cmd += D_80084B90[c], &track->delta);
                        } else if (c >= 0x13 && c < 0x24) {
                            D_80084C2C[c - 0x13](track);
                            if (track->active && !track->next) {
                                track->cmd = func_80057E30(track->cmd += D_80084B90[c], &track->delta);
                            } else {
                                track->next = 0;
                            }
                        } else {
                            D_80084C2C[10](track);
                        }
                    }
                }
            }
            if (--left == 0) {
                break;
            }
        }
    }
    D_80084AC0[D_80084C78->type][2](D_80084C78);
}
