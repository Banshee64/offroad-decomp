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
    s32 base;
    s32 pos;
} Stream;

typedef struct {
    u8 unk0[0xE];
    u16 count;
    u8 compression;
    u8 unk11[3];
    s32 packed;
    s32 size;
    s32 read;
    u8 unk1C[4];
} BankHeader;

typedef struct {
    u8 unk0[0x20];
    void *data;
} Bank;

typedef struct {
    u8 unk0[0xC];
    Bank *bank;
} Player;

extern BankHeader D_8008DF10;
extern Player *D_8008DF30;
extern s32 D_8008DF34;
extern s32 D_8008DF38;
extern Stream *D_8008DF48;
extern s32 D_8008DF4C;
extern s32 D_8008DF50;
extern s32 func_80057184(u8, s32, s32, void *, s32);
extern s32 func_800573D0(void *, s32, Stream *);
extern s32 func_80057424(Stream *, s32, s32);
extern void func_8005B570(s32);
extern s32 func_8005B5F8(void);
extern void func_8005B668(void);

/* Open a sample bank and load (or decompress) its data. */
s32 func_8005BB94(Player *player, s32 file, s32 keepOpen, void *data)
{
    s32 result;
    s32 size;
    s32 read;

    D_8008DF50 = 0;
    D_8008DF34 = file;
    result = 0;
    D_8008DF30 = player;
    if (D_8008DF30 != 0) {
        if (func_8005B5F8() == 0) {
            func_8005B570(1);
            return 0;
        }
        if (func_80057424(D_8008DF48, 0, 0) != 0) {
            func_8005B570(3);
            return 0;
        }
        if (func_800573D0(&D_8008DF10, 0x20, D_8008DF48) != 0x20) {
            func_8005B570(2);
            return 0;
        }
        D_8008DF38 = D_8008DF10.count;
        result = D_8008DF10.size;
        D_8008DF30->bank->data = data;
        if (D_8008DF10.compression == 0) {
            size = D_8008DF10.size;
            read = func_800573D0(D_8008DF30->bank->data, size, D_8008DF48);
            if (size != read) {
                func_8005B570(2);
                return 0;
            }
            D_8008DF4C = D_8008DF10.size + 0x20;
        } else {
            if (func_80057184(D_8008DF10.compression, D_8008DF34, 0x20, D_8008DF30->bank->data, D_8008DF10.size) < 0) {
                return 0;
            }
            D_8008DF4C = D_8008DF10.packed + 0x20;
        }
        if (keepOpen != 1) {
            func_8005B668();
        }
        D_8008DF50 = 1;
    }
    return result;
}

void func_8005BD54(void)
{
    func_8005B668();
    D_8008DF50 = 0;
}
