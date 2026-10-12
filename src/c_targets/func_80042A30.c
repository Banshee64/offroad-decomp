float func_80042A30(float value) {
    float result;
    if (value != 0.0f) result = 1.0f / value;
    else {
        result = 9999900000000.0f; /* ROM bits 0x55118488; neither infinity nor 1e13f. */
        __asm__ volatile("nop" : : "f"(result));
    }
    return result;
}
__asm__("nop\n\tnop\n\tnop");
