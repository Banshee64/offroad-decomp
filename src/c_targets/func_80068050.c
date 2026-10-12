typedef struct {
    unsigned short type;
    unsigned char status;
    unsigned char error;
} SemanticPlugStatus;
typedef struct SemanticMesgQueue SemanticMesgQueue;
typedef struct {
    unsigned long ramarray[15];
    unsigned long pifstatus;
} SemanticPifRam;
typedef struct {
    SemanticPlugStatus data[4];
    void *message;
    unsigned char bitpattern;
    unsigned char reserve[19];
} SemanticPlugLocals;
extern SemanticPifRam D_8012C2E8;
extern unsigned char D_800970E4;
extern void func_800665A4(void);
extern void func_80066610(void);
extern void func_800681CC(unsigned char command);
extern void func_80068290(unsigned char *pattern, SemanticPlugStatus *data);
extern long func_80066490(long direction, void *address);
extern long func_800623F0(SemanticMesgQueue *queue, void **message, long flags);
long func_80068050(SemanticMesgQueue *queue, unsigned char *pattern) {
    register SemanticMesgQueue *queue_value __asm__("$18");
    register unsigned char *pattern_value __asm__("$23");
    register long result __asm__("$22");
    register SemanticPifRam *pif_value __asm__("$20");
    register SemanticPlugStatus *data_base __asm__("$21");
    register void **message_ptr __asm__("$17");
    SemanticPlugLocals locals;
    register unsigned char bits __asm__("$19");
    register int crc_error_count __asm__("$16");
    __asm__ ("" : "=r"(queue_value) : "0"(queue));
    __asm__ ("" : "=r"(pattern_value) : "0"(pattern), "r"(queue_value));
    result = 0;
    __asm__ ("" : "=r"(bits) : "0"(0), "r"(pattern_value));
    __asm__ ("" : "=r"(crc_error_count) : "0"(3), "r"(bits));
    __asm__ volatile ("" : : "r"(crc_error_count));
    func_800665A4();
    pif_value = &D_8012C2E8;
    message_ptr = &locals.message;
    data_base = locals.data;
    while (1) {
        __asm__ volatile ("L8006809C_semantic:");
        func_800681CC(0);
        result = func_80066490(1, pif_value);
        func_800623F0(queue_value, message_ptr, 1);
        result = func_80066490(0, pif_value);
        func_800623F0(queue_value, message_ptr, 1);
        __asm__ volatile (
            ".set noreorder
"
            "addiu $4,$sp,0x24
"
            "jal func_80068290
"
            "addiu $5,$sp,0x10
"
            ".set reorder"
            : : : "$4", "$5", "$31", "memory"
        );
        __asm__ volatile (
            ".set noreorder
"
            "lui $2,%%hi(D_800970E4)
"
            "lbu $2,%%lo(D_800970E4)($2)
"
            "blez $2,3f
"
            "move $4,$0
"
            "move $5,$2
"
            "move $3,%3
"
            "1:
"
            "lbu $2,2($3)
"
            "andi $2,$2,4
"
            "bnezl $2,2f
"
            "addiu $4,$4,1
"
            "j 3f
"
            "addiu %2,%2,-1
"
            "2:
"
            "slt $2,$4,$5
"
            "bnez $2,1b
"
            "addiu $3,$3,4
"
            "3:
"
            "lui $3,%%hi(D_800970E4)
"
            "lbu $3,%%lo(D_800970E4)($3)
"
            "xor $2,$4,$3
"
            "sltu $2,$0,$2
"
            "subu $2,$0,$2
"
            "and %2,%2,$2
"
            "bgtz %2,L8006809C_semantic
"
            "nop
"
            "beqz $3,5f
"
            "move $4,$0
"
            "li $6,1
"
            "move $5,$3
"
            "addiu $3,$sp,0x10
"
            "4:
"
            "lbu $2,3($3)
"
            "bnezl $2,6f
"
            "addiu $4,$4,1
"
            "lbu $2,2($3)
"
            "andi $2,$2,1
"
            "beqzl $2,6f
"
            "addiu $4,$4,1
"
            "sllv $2,$6,$4
"
            "or %0,%0,$2
"
            "addiu $4,$4,1
"
            "6:
"
            "slt $2,$4,$5
"
            "bnez $2,4b
"
            "addiu $3,$3,4
"
            "5:
"
            ".set reorder"
            : "=r"(bits)
            : "0"(bits), "r"(crc_error_count), "r"(data_base)
            : "$2", "$3", "$4", "$5", "$6"
        );
        func_80066610();
        *pattern_value = bits;
        __asm__ volatile ("" : : "r"(result));
        return result;
    }
}
