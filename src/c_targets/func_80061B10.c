/* strlen: length of a string. Not aliased (compiler builtin). */
int func_80061B10(const char *string) {
    const char *end = string;
    while (*end != 0) end++;
    return end - string;
}
