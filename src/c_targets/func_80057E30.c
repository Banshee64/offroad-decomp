/* ido: 5.3 */
/* section: .bss 0x8008DAE0 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef unsigned long long u64;
typedef float f32;
typedef struct {
    u8 unk0[0x18];
    void *channels;
    void *tracks;
} Player;

extern s32 D_80084B08;
extern u8 D_80084C74;
extern void *D_80084C78;
extern void *D_80084C7C;
extern Player *D_80084C80;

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
