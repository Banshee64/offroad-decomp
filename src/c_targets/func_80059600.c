/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
extern f32 D_80084CF0;
extern f32 D_80087BF0;

void func_80059600(u32 arg0) {
    D_80084CF0 = D_80087BF0 / (f32) arg0;
}
