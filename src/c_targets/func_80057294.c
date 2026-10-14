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
typedef long long s64;

/* Ticks per audio frame for a tempo (64-bit fixed point). */
u32 func_80057294(s16 rate, s16 tempo, s16 resolution)
{
    return (u64)((s64)resolution * 0x10000 * tempo) / 60 / rate;
}
