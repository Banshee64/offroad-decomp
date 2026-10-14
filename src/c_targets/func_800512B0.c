/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern s32 (*D_80084A90)(s32, s32);
extern s32 D_80084A94;

void func_800512B0(s32 arg0) {
    if (D_80084A90 != 0) {
        D_80084A90(D_80084A94, arg0);
    }
}
