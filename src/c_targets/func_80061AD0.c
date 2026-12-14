/* strchr: first occurrence of a character in a string, or 0. Not aliased:
 * host string.h defines strchr as a macro. */
char *func_80061AD0(const char *string, int character) {
    while (*string != (char)character) {
        if (*string == 0) return 0;
        string++;
    }
    return (char *)string;
}
