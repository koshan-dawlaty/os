#ifndef CODEGEN_H
#define CODEGEN_H

#include "lib/array.h"
#include "lib/list.h"
#include <lib/compiler/ast.h>
#include <lib/compiler/ir.h>
#include <types.h>

struct codegen_func
{
    size_t start_offset;
	size_t num_args;
    char *name;
};

struct codegen_label
{
    /* absolute offset in the code of the jump */
    size_t jump_offset;
    /* absolute offset in the code of where the jump will go */
    size_t label_offset;

    size_t label_num;
};

struct bytecode_array
{
    u8 *items;
    size_t capacity;
    size_t num;

    struct
    {
        struct codegen_label *items;
        size_t capacity;
        size_t num;
    } labels;

    /* FIXME: this should probably be a hashmap */
    struct
    {
        struct codegen_func *items;
        size_t capacity;
        size_t num;
    } functions;

    /* offset from the stack pointer since entering the function */
    size_t stack_offset;

    /* list of struct variables in current scope */
    struct list current_scope_vars;
};



static inline void codegen_init_bytecode(struct bytecode_array *code)
{
    ARRAY_MACRO_INIT(*code);
    ARRAY_MACRO_INIT(code->labels);
    ARRAY_MACRO_INIT(code->functions);

    code->stack_offset = 0;
    list_init_head(&code->current_scope_vars);
}

struct codegen_value
{
    enum codegen_value_type
    {
        CODEGEN_VALUE_REGISTER,
        /* refrence to something in memory */
        CODEGEN_VALUE_MEMORY,
        CODEGEN_VALUE_IMMEDIATE,
        CODEGEN_VALUE_STACK,
    } type;
    union
    {
        u64 value;
        u8 reg;
        union
        {
            u8 reg;
        } memory;
    };
};

#define CODEGEN_VALUE_INIT(type, val) ((struct codegen_value){type, val})

void generate_function(struct bytecode_array *code,
                       struct ast_top_statement *function);
struct codegen_value *generate_expr(struct bytecode_array *code,
                                    struct ast_expr *expr);
void generate_mov(struct bytecode_array *code, struct codegen_value *dest,
                  struct codegen_value *src);

int codegen_run(struct bytecode_array *code);
void generate_return(struct bytecode_array *code);

void codegen_generate_ir(struct bytecode_array *code,
                         struct ir_program *program);

#endif
