/* Hardware single-precision square root. */
float func_8005D190(float value) {
#ifdef OFFROAD_HOST_TEST
    return __builtin_sqrtf(value);
#else
    float result;

    __asm__ volatile("sqrt.s %0, %1" : "=f"(result) : "f"(value));
    return result;
#endif
}
