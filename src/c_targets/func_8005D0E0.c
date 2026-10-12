typedef struct { char pad[0x16]; short value; } SemanticTarget;
void func_8005D0E0(int unused, SemanticTarget *target, short value) {
    target->value = value;
}
