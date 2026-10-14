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
    s32 base;
    s32 pos;
} Stream;

extern s32 D_8008DF10[8];
extern s32 D_8008DF28;
extern s32 D_8008DF30;
extern s32 D_8008DF34;
extern Stream *D_8008DF48;
extern s32 func_800573D0(void *, s32, Stream *);
extern s32 func_80057424(Stream *, s32, s32);
extern void func_8005B570(s32);
extern s32 func_8005B5F8(void);
extern void func_8005B668(void);

s32 func_8005BAD0(s32 arg0, s32 arg1)
{
    s32 result = 0;

    D_8008DF34 = arg1;
    D_8008DF30 = arg0;
    if (D_8008DF30 != 0) {
        if (func_8005B5F8() == 0) {
            func_8005B570(1);
            return 0;
        }
        if (func_80057424(D_8008DF48, 0, 0) != 0) {
            func_8005B570(3);
            return 0;
        }
        if (func_800573D0(D_8008DF10, 0x20, D_8008DF48) != 0x20) {
            func_8005B570(2);
            return 0;
        }
        result = D_8008DF28;
        func_8005B668();
    }
    return result;
}
