double func_80064C20(double input, int exponent) {
    int scale;

    if (exponent) {
        scale = 1 << exponent;
        input *= (double)scale;
    }
    return input;
}
