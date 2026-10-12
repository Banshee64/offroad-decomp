/* kmc-flags: -g */
extern float func_80046738(void);

/* |func_80046738()|, like func_800468B8 for func_80046888. */
float func_80046768(void)
{
    float value = func_80046738();

    return __builtin_fabsf(value);
}
