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
    s32 flags;
    s32 values[14];
} SeqConfig;

extern s32 D_80084AE8;
extern s32 D_80084AEC;
extern s32 D_80084AF0;
extern s32 D_80084AF4;
extern s32 D_80084AF8;
extern s32 D_80084AFC;
extern s32 D_80084B00;
extern s32 D_80084B04;
extern s32 D_80084B08;
extern s32 D_80084B0C;
extern s32 D_80084B10;
extern s32 D_80084B14;
extern s32 D_80084B18;
extern s32 D_80084B1C;

/* Apply the fields of a sequencer configuration selected by its flags. */
void func_80051030(SeqConfig *config)
{
    if (config->flags & 0x1) {
        D_80084AE8 = config->values[0];
    }
    if (config->flags & 0x2) {
        D_80084AEC = config->values[1];
    }
    if (config->flags & 0x4) {
        D_80084AF0 = config->values[2];
    }
    if (config->flags & 0x8) {
        D_80084AF4 = config->values[3];
    }
    if (config->flags & 0x10) {
        D_80084AF8 = config->values[4];
    }
    if (config->flags & 0x20) {
        D_80084AFC = config->values[5];
    }
    if (config->flags & 0x40) {
        D_80084B00 = config->values[6];
    }
    if (config->flags & 0x80) {
        D_80084B04 = config->values[7];
    }
    if (config->flags & 0x100) {
        D_80084B08 = config->values[8];
    }
    if (config->flags & 0x200) {
        D_80084B0C = config->values[9];
    }
    if (config->flags & 0x400) {
        D_80084B10 = config->values[10];
    }
    if (config->flags & 0x800) {
        D_80084B14 = config->values[11];
    }
    if (config->flags & 0x1000) {
        D_80084B18 = config->values[12];
    }
    if (config->flags & 0x2000) {
        D_80084B1C = config->values[13];
    }
}

/* Return the full current configuration. */
void func_800511F8(SeqConfig *config)
{
    config->flags = 0;
    config->values[0] = D_80084AE8;
    config->values[1] = D_80084AEC;
    config->values[2] = D_80084AF0;
    config->values[3] = D_80084AF4;
    config->values[4] = D_80084AF8;
    config->values[5] = D_80084AFC;
    config->values[6] = D_80084B00;
    config->values[7] = D_80084B04;
    config->values[8] = D_80084B08;
    config->values[9] = D_80084B0C;
    config->values[10] = D_80084B10;
    config->values[11] = D_80084B14;
    config->values[12] = D_80084B18;
    config->values[13] = D_80084B1C;
}
