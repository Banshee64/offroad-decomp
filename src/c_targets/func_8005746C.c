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
    u32 active : 1;
    u32 rest : 31;
    u8 unk4[0x14];
} Entry;

typedef struct {
    u32 active : 1;
    u32 rest : 31;
    u8 unk4[9];
    u8 unkD;
    u8 unkE[0x42];
} Channel;

typedef struct {
    u32 active : 1;
    u32 playing : 1;
    u32 rest : 30;
    u8 unk4[0x10];
} Voice;

typedef struct {
    u8 unk0[0x18];
    Entry *entries;
    Channel *channels;
    Voice *voices;
} Player;

extern u32 D_80084AFC;
extern u32 D_80084B04;
extern u32 D_80084B08;
extern s32 D_8008B6B8;
extern char D_8008B6D0[128];
extern char D_8008B750[128];
extern char D_8008B7D0[128];
extern char D_8008B850[128];
extern Player *func_80051324(void);

void func_8005746C(s32 arg0)
{
}

s32 func_80057474(s32 arg0)
{
    return 1;
}

s32 *func_80057480(s32 arg0)
{
    return &D_8008B6B8;
}

s32 func_80057490(s32 arg0, s32 arg1, s32 arg2, s32 arg3)
{
    return 0;
}

void func_800574A8(s32 arg0)
{
}

char *func_800574B0(void)
{
    Player *player = func_80051324();
    s32 n = D_80084B04 > 0x7F ? 0x7F : D_80084B04;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            D_8008B6D0[i] = player->entries[i].active ? '1' : '0';
        }
        D_8008B6D0[n] = 0;
    }
    return D_8008B6D0;
}

char *func_80057650(void)
{
    Player *player = func_80051324();
    s32 n = D_80084B08 > 0x7F ? 0x7F : D_80084B08;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            D_8008B750[i] = player->channels[i].active ? '1' : '0';
        }
        D_8008B750[n] = 0;
    }
    return D_8008B750;
}

s32 func_800577EC(s32 index)
{
    Player *player = func_80051324();

    if (player != 0) {
        return player->channels[index].unkD;
    }
    return -1;
}

char *func_80057838(void)
{
    Player *player = func_80051324();
    s32 n = D_80084AFC > 0x7F ? 0x7F : D_80084AFC;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            D_8008B7D0[i] = player->voices[i].active ? '1' : '0';
        }
        D_8008B7D0[n] = 0;
    }
    return D_8008B7D0;
}

char *func_800579D4(void)
{
    Player *player = func_80051324();
    s32 n = D_80084AFC > 0x7F ? 0x7F : D_80084AFC;
    s32 i;

    if (player != 0) {
        for (i = 0; i < n; i++) {
            D_8008B850[i] = player->voices[i].playing ? '1' : '0';
        }
        D_8008B850[n] = 0;
    }
    return D_8008B850;
}
