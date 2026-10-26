/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
typedef unsigned int u32;
typedef int s32;

extern s32 D_80084B28;
extern volatile s32 D_80084B2C;
extern s32 D_80084B30;
extern u32 D_80084B34;
extern void func_80057CE8(void);
extern void func_8005925C(void);

/* Audio frame tick: advance the frame count and the 16.16 tick clock
 * (D_80084B2C is volatile: its address is handed to the player). */
s32 func_80057308(void)
{
    D_80084B28++;
    D_80084B34 += 0x85555;
    D_80084B2C += D_80084B34 >> 16;
    D_80084B34 &= 0xFFFF;
    if (D_80084B30 != 0) {
        func_80057CE8();
        func_8005925C();
    }
    return 0;
}
