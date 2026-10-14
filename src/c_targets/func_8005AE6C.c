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
    u32 rest : 5;
    u8 unk1;
    u8 voice;
    u8 unk3[5];
    struct {
        u8 unk0[0x10];
        u16 release;
    } *sound;
    u8 unkC[4];
    s32 endTime;
} Note;

typedef struct {
    u8 unk0[0x1C];
} Voice;

extern s32 D_80084D00;
extern Voice *D_8008B590;
extern s32 *D_8008DBB8;
extern void func_8005CF90(s32, Voice *, s32, s32);
extern void func_8005D0E0(s32, Voice *, s32);

void func_8005AE6C(Note *note)
{
    func_8005D0E0(D_80084D00, &D_8008B590[note->voice], 0);
    func_8005CF90(D_80084D00, &D_8008B590[note->voice], 0, note->sound->release * 1000);
    note->b30 = 1;
    note->b29 = 0;
    note->endTime = *D_8008DBB8 + note->sound->release;
}
