/* ido: 5.3 */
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
    u32 active : 1;
    u32 releasing : 1;
    u32 b29 : 1;
    u32 rest : 5;
    u8 unk1;
    u8 voice;
    u8 channel;
    u8 priority;
    u8 velocity;
    u8 pan;
    u8 stop;
    u8 *region;
    s32 wave;
    u32 time;
} Note;

typedef struct {
    u8 unk0;
    u8 channel;
    u8 unk2[0xF];
    u8 notes;
} Event;

typedef struct {
    u8 unk0[6];
    u8 notes;
} SeqState;

extern SeqState *D_8008DBA0;
extern u32 *D_8008DBB8;
extern void func_80059914(void);

/* Claim a note slot for an event and start it. */
void func_8005ABE4(Note *note, Event *event, u8 *region, s32 wave, u8 velocity, u8 pan)
{
    note->active = 1;
    note->releasing = 0;
    note->b29 = 1;
    note->channel = event->channel;
    note->priority = *region;
    note->velocity = velocity;
    note->pan = pan;
    note->stop = 0;
    note->region = region;
    note->wave = wave;
    note->time = *D_8008DBB8;
    event->notes++;
    D_8008DBA0->notes++;
    func_80059914();
}
