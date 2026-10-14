/* ido: 5.3 */
/* section: .bss 0x8008DEC8 */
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
} Note;

typedef struct {
    u32 b31 : 1;
    u32 muted : 1;
    u32 b29 : 1;
    u32 pending : 1;
    u32 rest : 28;
    u8 unk4[0xD];
    u8 notes;
    u8 unk12[0x3E];
} Event;

typedef struct {
    u8 unk0[6];
    u8 notes;
} SeqState;

typedef struct {
    u8 unk0[0x1C];
} Voice;

extern s32 D_80084D00;
extern Voice *D_8008B590;
extern SeqState *D_8008DBA0;
extern Event *D_8008DBA8;
extern void func_80057FCC(Event *);
extern void func_8005CB00(s32, Voice *);
extern void func_8005CD80(s32, Voice *);

/* Stop and free a note's voice; finish its event when no notes remain. */
void func_8005AC94(Note *note)
{
    static Event *event;

    func_8005CD80(D_80084D00, &D_8008B590[note->voice]);
    func_8005CB00(D_80084D00, &D_8008B590[note->voice]);
    event = &D_8008DBA8[note->channel];
    D_8008DBA0->notes--;
    event->notes--;
    if (event->notes == 0 && event->pending && !event->muted) {
        func_80057FCC(event);
    }
    note->active = 0;
    note->releasing = 0;
    note->b29 = 0;
}
