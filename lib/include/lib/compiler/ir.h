#ifndef COMPILER_IR_H
#define COMPILER_IR_H

#include <lib/compiler/ast.h>
#include <types.h>

struct ir_label
{
    struct ir_instruction *instruction;
};

struct ir_func
{
    struct list instructions;
    size_t register_offset;
    size_t current_scope_depth;

    struct
    {
        struct ir_label *items;
        size_t num;
        size_t capacity;
    } labels;

    struct
    {
        struct ir_variable **items;
        size_t num;
        size_t capacity;
    } variables;

    size_t args_num;

    char *name;
};

struct ir_program
{

    /* this (and variables) should probably a hashmap but i dont want to make
     * one right now
     */
    struct
    {
        struct ir_func **items;
        size_t num;
        size_t capacity;
    } functions;
};

static inline void ir_program_init(struct ir_program *program)
{
    program->functions.items = NULL;
    program->functions.num = 0;
    program->functions.capacity = 0;
}

#define IR_PROGRAM_CURRENT_INS(program)                                        \
    (containerof(((program)->instructions.prev), struct ir_instruction, list))

struct ir_value
{
    union
    {
        struct
        {
            size_t num;
        } var;
        struct
        {
            size_t label_num;
        } label;
        struct
        {
            u64 addr;
        } ptr;
        u64 value;
    };

    enum
    {
        IR_VALUE_IMMEDIATE,
        IR_VALUE_REIGSTER,
        IR_VALUE_LABEL,
    } type;
};

struct ir_value *ir_value_alloc_immediate(struct ir_func *, ptr_t value);
struct ir_value *ir_value_alloc_reg(struct ir_func *);

struct ir_variable_version
{
    struct ir_value *var;
    size_t scope_depth;
};

struct ir_variable
{
    char *name;

    struct
    {
        struct ir_variable_version *items;
        size_t num;
        size_t capacity;
    } values;
};

struct ir_variable *ir_variable_alloc(const char *name);

enum ir_operation_type
{
    /* one = two (operator) three */
    IR_OP_ADD,
    IR_OP_SUB,
    IR_OP_MUL,

    IR_OP_STORE,
    IR_OP_LOAD,

    /* the way that this should actually work is that values are, in ir,
       initally all on the stack, then registers are found for ones where the
       address is not taken

       another way to do this would be by having the register
       allocation not assign a processor register to a ir register if it is
       marked as having its address taken
    */
    /* one = address of two */
    IR_OP_ADDR_OF,

    /* one = two */
    IR_OP_MOV,

    /* return value = one */
    IR_OP_RET,

    /* jump to two if one is zero */
    IR_OP_JZ,
    IR_OP_JNZ,

    /* unconditionally jump to one */
    IR_OP_JMP,

    /* set one to two == three */
    IR_OP_SET_EQ,
    /* set one to two <= three */
    IR_OP_SET_LE,
    /* set one to two < three */
    IR_OP_SET_LESS,

    IR_OP_SET_GE,
    IR_OP_SET_GREATER,

    /* set one to true if two is not zero */
    IR_OP_SET_NZ,

    IR_OP_INVALID,
};

struct ir_phi_reg
{
    struct ir_value *reg;
    /* the operation at the assignment to this register */
    struct ir_operation *op;
};

struct ir_operation
{
    union
    {
        struct
        {
            enum ir_operation_type type;
            struct ir_value *one, *two, *three;
        };

        struct
        {
            struct ir_value *dest;
            /* FIXME: this should probably be a list/array, which is why this is
             * not an ir_operation_type  */
            struct ir_phi_reg one;
            struct ir_phi_reg two;
        } phi;
    };

    bool is_phi;
};

struct ir_instruction
{
    union
    {
        struct ir_operation op;

        /* this maybe does not need to be here, but it makes printing /
         * debugging easier */
        struct
        {
            size_t label_num;
        } label;

        struct
        {
            struct ir_value *return_value;
            struct
            {
                struct ir_value **items;
                size_t num;
                size_t capacity;
            } args;
            char *function_name;
        } call;
    };

    struct list list;
    enum ir_inst_type
    {
        IR_INST_OPERATION,
        IR_INST_LABEL,
        IR_INST_CALL
    } type;
};

struct ir_instruction *ir_inst_alloc_op(enum ir_operation_type type,
                                        struct ir_value *one,
                                        struct ir_value *two,
                                        struct ir_value *three);
void ir_add_instruction(struct ir_func *func, struct ir_instruction *ins);

void ir_display(struct ir_program *program, struct log_level *level);
void ir_value_log(struct ir_value *value, struct log_level *level);
void ir_instruction_log(struct log_level *level, struct ir_instruction *inst);

void ir_generate_block(struct ir_func *, struct list *statements);

void ir_generate_ast(struct ir_program *program, struct ast *ast);

#endif
