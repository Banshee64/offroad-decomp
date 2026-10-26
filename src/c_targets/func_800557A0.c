/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;

typedef struct {
    u32 b31 : 1;
    u32 b30 : 1;
    u32 b29 : 1;
    u32 b28 : 1;
    u32 b27 : 1;
    u32 b26 : 1;
    u32 hold : 1;
    u32 rest : 25;
    u8 unk4[4];
    s32 delta;
    u8 unkC[4];
    u8 type;
    u8 unk11[0xF];
    u32 frac;
    u8 unk24[4];
    u32 time;
    u8 unk2C[4];
    u8 *base;
    u8 *cmd;
    u8 unk38[0x18];
} Track;

typedef struct {
    u8 unk0[0x14];
    void (*handlers[16])(Track *);
} TrackType;

extern TrackType *D_80084AC0[];
extern u8 D_80084B90[];
extern void (*D_80084C2C[])(Track *);
extern u8 *func_80057E30(u8 *, s32 *);

/* Run a track's command stream forward from its current time to `end`:
 * channel commands (7-0x12) go to the track type's handlers, global ones
 * (0x13-0x23) to D_80084C2C, 0x11/0x12 are skipped and 0x22 (end of track)
 * stops early. Each step reads the next delta with func_80057E30.
 * Returns the track's new time; *out gets the last command reached. */
u32 func_800557A0(Track *t, u32 end, u8 **out)
{
    s32 pad[2];
    s32 delta;
    s32 done;
    u32 time;
    u8 *cmd;
    s32 op;

    time = t->time + (t->frac >> 16);
    delta = t->delta;
    cmd = t->cmd;
    while (1) {
        time += delta;
        if (time >= end) {
            done = 1;
            break;
        }
        op = *t->cmd;
        if (op == 0x22) {
            done = 0;
            break;
        }
        if (op != 0x11 && op != 0x12) {
            if (op >= 7 && op < 0x13) {
                D_80084AC0[t->type]->handlers[op - 5](t);
                t->cmd += D_80084B90[op];
                cmd = t->cmd;
                t->cmd = func_80057E30(t->cmd, &delta);
            } else if (op >= 0x13 && op < 0x24) {
                D_80084C2C[op - 0x13](t);
                if (!t->hold) {
                    t->cmd += D_80084B90[op];
                    cmd = t->cmd;
                    t->cmd = func_80057E30(t->cmd, &delta);
                } else {
                    cmd = t->cmd;
                    t->hold = 0;
                }
            } else {
                D_80084C2C[10](t);
                cmd = t->cmd;
            }
        } else {
            t->cmd += D_80084B90[op];
            cmd = t->cmd;
            t->cmd = func_80057E30(t->cmd, &delta);
        }
    }
    if (done) {
        t->delta = time - end;
        t->frac = 0;
        t->time = end;
    } else {
        t->delta = 0;
        t->frac = 0;
        t->time = time;
    }
    *out = cmd;
    return t->time;
}
