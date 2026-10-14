/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 (*D_8008B6C0)();

void func_8005714C(void) {
    if (D_8008B6C0 != 0) {
        D_8008B6C0();
    }
}
