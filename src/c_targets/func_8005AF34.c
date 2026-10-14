/* ido: 5.3 */
/* section: .bss 0x8008DECC */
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
    u8 unk0;
    u8 volume;
    u8 unk2[0xC];
    u16 attack;
    u8 unk10[3];
    u8 gain;
} Region;

typedef struct {
    u32 active : 1;
    u32 releasing : 1;
    u32 starting : 1;
    u32 rest : 5;
    u8 unk1;
    u8 voice;
    u8 channel;
    u8 priority;
    u8 velocity;
    u8 volume;
    u8 stop;
    Region *region;
} Note;

typedef struct {
    u8 unk0[3];
    u8 kind;
    u8 unk4[9];
    u8 volume;
    u8 unkE[0x42];
} Event;

typedef struct {
    u8 unk0[0x1C];
} Voice;

extern s32 D_80084B20;
extern u8 D_80084CDC;
extern u8 D_80084CE0;
extern s32 D_80084D00;
extern Voice *D_8008B590;
extern Event *D_8008DBA8;
extern void func_8005CF90(s32, Voice *, s16, s32);

/* Recompute a note's volume from note, region, event and master levels. */
void func_8005AF34(Note *note)
{
    static u32 vol;
    static Event *event;

    event = &D_8008DBA8[note->channel];
    if (event->kind == 0) {
        vol = (u32)(note->volume * note->region->volume * event->volume * D_80084CDC) >> 13;
    } else {
        vol = (u32)(note->volume * note->region->volume * event->volume * D_80084CE0) >> 13;
    }
    vol = (note->region->gain * vol) >> 7;
    if (D_80084B20 != 0) {
        func_8005CF90(D_80084D00, &D_8008B590[note->voice], vol, note->region->attack * 1000);
    }
    note->starting = 0;
}
