#include "stddef.h"
#include <container_of.h>
#include <lib/array.h>
#include <lib/assert.h>
#include <lib/compiler/ast.h>
#include <lib/compiler/ir.h>
#include <lib/list.h>
#include <lib/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <types.h>

/* these maybe shouldn't be a pointer, but we could add types to ir_value in the
 * future */
struct ir_value *ir_value_alloc_reg(struct ir_func *func)
{
    struct ir_value *out = malloc(sizeof(struct ir_value));
    out->type = IR_VALUE_REIGSTER;
    out->var.num = func->register_offset;
    func->register_offset++;
    return out;
}
struct ir_value *ir_value_alloc_immediate(struct ir_func *func, ptr_t value)
{
    struct ir_value *out = malloc(sizeof(struct ir_value));
    out->type = IR_VALUE_IMMEDIATE;
    out->value = value;
    return out;
}
struct ir_value *ir_value_alloc_label(struct ir_func *func,
                                      struct ir_instruction *inst)
{
    struct ir_value *out = malloc(sizeof(struct ir_value));
    out->type = IR_VALUE_LABEL;
    array_macro_append(&func->labels, (struct ir_label){inst});
    out->label.label_num = func->labels.num - 1;
    return out;
}
struct ir_value *ir_value_alloc_ptr(u64 addr)
{
    struct ir_value *out = malloc(sizeof(struct ir_value));
    out->ptr.addr = addr;
    return out;
}

struct ir_variable *ir_variable_alloc(const char *name)
{
    struct ir_variable *out = malloc(sizeof(struct ir_variable));
    out->name = strdup(name);
    out->values.capacity = 0;
    out->values.num = 0;
    out->values.items = NULL;
    return out;
}

static void ir_variable_append(struct ir_func *func, struct ir_variable *var)
{
    array_macro_append(&func->variables, var);
}

struct ir_func *ir_func_alloc(struct ast_function_declare *func_def)
{
    struct ir_func *out = malloc(sizeof(struct ir_func));
    list_init_head(&out->instructions);

    out->args_num = 0;

    out->register_offset = 0;
    out->current_scope_depth = 0;

    out->labels.items = NULL;
    out->labels.num = 0;
    out->labels.capacity = 0;

    out->variables.items = NULL;
    out->variables.num = 0;
    out->variables.capacity = 0;

    struct list *pos;
    list_for_each(pos, &func_def->args_head)
    {
        struct ast_function_arg_def *arg =
            containerof(pos, struct ast_function_arg_def, list);

        struct ir_variable *var = ir_variable_alloc(arg->name);

        /* parameters use the first registers in the function */
        struct ir_variable_version version = (struct ir_variable_version){
            ir_value_alloc_reg(out), out->current_scope_depth};
        array_macro_append(&var->values, version);

        ir_variable_append(out, var);
        out->args_num++;
    }
    out->name = strdup(func_def->name);

    return out;
}

struct ir_variable *ir_variable_lookup(struct ir_func *func, const char *name)
{
    for (size_t i = 0; i < func->variables.num; i++)
    {
        struct ir_variable *var = func->variables.items[i];
        if (!strcmp(var->name, name))
        {
            return var;
        }
    }

    return NULL;
}

const char *ir_operation_type_str(enum ir_operation_type type)
{
    switch (type)
    {
    case IR_OP_ADD:
        return "ADD";
    case IR_OP_SUB:
        return "SUB";
    case IR_OP_MOV:
        return "MOV";
    case IR_OP_RET:
        return "RET";
    case IR_OP_MUL:
        return "MUL";
    case IR_OP_INVALID:
        return "INVALID";
    case IR_OP_JZ:
        return "JZ";
    case IR_OP_JNZ:
        return "JNZ";
    case IR_OP_SET_EQ:
        return "SET EQ";
    case IR_OP_SET_LE:
        return "SET LE";
    case IR_OP_SET_GE:
        return "SET GE";
    case IR_OP_SET_NZ:
        return "SET NZ";
    case IR_OP_JMP:
        return "JMP";
    case IR_OP_STORE:
        return "STORE";
    case IR_OP_LOAD:
        return "LOAD";
    case IR_OP_ADDR_OF:
        return "ADDR_OF";
    case IR_OP_SET_LESS:
        return "SET LESS";
    case IR_OP_SET_GREATER:
        return "SET GREATER";
    }
}

struct ir_instruction *ir_inst_alloc_op(enum ir_operation_type type,
                                        struct ir_value *one,
                                        struct ir_value *two,
                                        struct ir_value *three)
{
    struct ir_instruction *out = malloc(sizeof(struct ir_instruction));
    out->op.type = type;
    out->op.one = one;
    out->op.two = two;
    out->op.three = three;
    out->op.is_phi = false;
    out->list = LIST_INIT();
    out->type = IR_INST_OPERATION;

    return out;
}

struct ir_instruction *ir_inst_alloc_label(size_t label_num)
{
    struct ir_instruction *out = malloc(sizeof(struct ir_instruction));
    out->list = LIST_INIT();
    out->type = IR_INST_LABEL;
    out->label.label_num = label_num;
    return out;
}

struct ir_instruction *ir_inst_alloc_call(const char *function_name,
                                          struct ir_value *return_value)
{
    struct ir_instruction *out = malloc(sizeof(struct ir_instruction));
    out->list = LIST_INIT();
    out->type = IR_INST_CALL;
    out->call.return_value = return_value;
    out->call.function_name = strdup(function_name);

    ARRAY_MACRO_INIT(out->call.args);
    return out;
}

struct ir_operation *ir_operation_alloc_phi(struct ir_value *dest,
                                            struct ir_phi_reg one,
                                            struct ir_phi_reg two)
{
    struct ir_operation *out = malloc(sizeof(struct ir_operation));
    out->phi.dest = dest;
    out->phi.one = one;
    out->phi.two = two;
    out->is_phi = true;
    return out;
}

void ir_add_instruction(struct ir_func *func, struct ir_instruction *ins)
{
    list_push_end(&ins->list, &func->instructions);
}

struct ir_value *ast_value_convert_ir(struct ir_func *func,
                                      struct ast_value value)
{
    if (value.is_var)
    {
        struct ir_variable *var = ir_variable_lookup(func, value.varname);

        NOT_NULL(var, "undeclared variable %s", value.varname);

        /* FIXME: this will make it so that the most recent version is always
         * used before converting to ssa, which is stupid */
        struct ir_variable_version prev_version = var->values.items[0];
        return prev_version.var;
    }
    else
    {
        return ir_value_alloc_immediate(func, value.literal.integer);
    }
}

struct ir_value *ir_generate_label(struct ir_func *func)
{
    struct ir_value *label_value =
        ir_value_alloc_label(func, IR_PROGRAM_CURRENT_INS(func));
    struct ir_instruction *label_op =
        ir_inst_alloc_label(label_value->label.label_num);
    list_push_end(&label_op->list, &func->instructions);
    return label_value;
}

struct ir_value *ir_generate_expr_impl(struct ir_func *func,
                                       struct ast_expr *expr)
{
    switch (expr->type)
    {
    case AST_EXPRESSION_CALL:;

        struct ir_value *return_value = ir_value_alloc_reg(func);
        struct ir_instruction *call_inst =
            ir_inst_alloc_call(expr->call.function_name, return_value);
        struct list *pos;
        list_for_each(pos, &expr->call.arguments_head)
        {
            struct ast_function_arg *arg =
                containerof(pos, struct ast_function_arg, list);
            struct ir_value *arg_value = ir_generate_expr_impl(func, arg->expr);
            array_macro_append(&call_inst->call.args, arg_value);
        }
        ir_add_instruction(func, call_inst);
        return return_value;
    case AST_EXPRESSION_VALUE:;
        return ast_value_convert_ir(func, expr->value);
    case AST_EXPRESSION_UNARY_OPERATOR:
    {
        struct ir_value *value =
            ir_generate_expr_impl(func, expr->unary_operator.expr);
        struct ir_value *out = ir_value_alloc_reg(func);
        switch (expr->unary_operator.operator)
        {
        case TOKEN_STAR:;
            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_LOAD, out, value, NULL));
            break;
        case TOKEN_REFERENCE:
            ir_add_instruction(
                func, ir_inst_alloc_op(IR_OP_ADDR_OF, out, value, NULL));
            break;

        case TOKEN_INCREMENT:
            ir_add_instruction(
                func, ir_inst_alloc_op(IR_OP_ADD, value, value,
                                       ir_value_alloc_immediate(func, 1)));
            break;
        default:
            PANIC("invalid unary operator %s",
                  token_type_str(expr->unary_operator.operator));
        }
        return out;
    }
    case AST_EXPRESSION_OPERATOR:;

        struct ir_value *out = ir_value_alloc_reg(func);
        struct ir_value *lhs = ir_generate_expr_impl(func, expr->lhs);
        struct ir_value *rhs = ir_generate_expr_impl(func, expr->rhs);

        enum ir_operation_type op_type = IR_OP_INVALID;
        switch (expr->operator)
        {
        case TOKEN_PLUS:
            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_ADD, out, lhs, rhs));
            break;
        case TOKEN_MINUS:
            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_SUB, out, lhs, rhs));
            break;
        case TOKEN_STAR:
            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_MUL, out, lhs, rhs));
            break;
        case TOKEN_LESS_EQUAL:
            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_SET_LE, out, lhs, rhs));
            break;
        case TOKEN_LESS:
            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_SET_LESS, out, lhs, rhs));
            break;
        case TOKEN_GREATER_EQUAL:
            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_SET_GE, out, lhs, rhs));
            break;
        case TOKEN_GREATER:
            ir_add_instruction(
                func, ir_inst_alloc_op(IR_OP_SET_GREATER, out, lhs, rhs));
            break;

        /* might not work */
        case TOKEN_ASSIGN:
            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_MOV, out, lhs, rhs));
            break;

        case TOKEN_EQUALS:
            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_SET_EQ, out, lhs, rhs));
            break;
        case TOKEN_AND:
        {
            /* this could be done by codegen, and there might be more
             * optimizations that could be done there */

            ir_add_instruction(
                func,
                ir_inst_alloc_op(IR_OP_MOV, out,
                                 ir_value_alloc_immediate(func, 0), NULL));

            struct ir_instruction *jump_op =
                ir_inst_alloc_op(IR_OP_JZ, lhs, NULL, NULL);
            ir_add_instruction(func, jump_op);

            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_SET_NZ, out, rhs, NULL));

            jump_op->op.two = ir_generate_label(func);
            break;
        }

        case TOKEN_OR:
        {
            ir_add_instruction(
                func,
                ir_inst_alloc_op(IR_OP_MOV, out,
                                 ir_value_alloc_immediate(func, 0), NULL));

            struct ir_instruction *jump_op =
                ir_inst_alloc_op(IR_OP_JNZ, lhs, NULL, NULL);
            ir_add_instruction(func, jump_op);
            struct ir_instruction *jump_op2 =
                ir_inst_alloc_op(IR_OP_JZ, rhs, NULL, NULL);
            ir_add_instruction(func, jump_op2);

            jump_op->op.two = ir_generate_label(func);

            ir_add_instruction(
                func,
                ir_inst_alloc_op(IR_OP_MOV, out,
                                 ir_value_alloc_immediate(func, 1), NULL));

            jump_op2->op.two = ir_generate_label(func);

            break;
        }
        default:
            PANIC("invalid operator token:%s", token_type_str(expr->operator));
        }

        return out;
    default:
        PANIC("unhandled expr type:%d", expr->type);
    }
}

struct ir_value *ir_generate_expr(struct ir_func *func, struct ir_value *dest,
                                  struct ast_expr *expr)
{
    if (expr->type == AST_EXPRESSION_VALUE)
    {
        struct ir_value *expr_value = ast_value_convert_ir(func, expr->value);
        struct ir_value *dest_value = dest;
        ir_add_instruction(
            func, ir_inst_alloc_op(IR_OP_MOV, dest_value, expr_value, NULL));
        return dest_value;
    }
    else
    {
        struct ir_value *result = ir_generate_expr_impl(func, expr);
        ir_add_instruction(func,
                           ir_inst_alloc_op(IR_OP_MOV, dest, result, NULL));
        return dest;
    }
}

void ir_generate_expr_assign(struct ir_func *func, struct ast_expr *expr)
{
    /* TODO: need to support statements like
     * 1 + 1
     * and
     * 1 + printf(...)
     */
    ASSERT((expr->type == AST_EXPRESSION_OPERATOR &&
            expr->operator == TOKEN_ASSIGN) ||
               expr->type == AST_EXPRESSION_UNARY_OPERATOR,
           "not implemented for expression statements");
    /* ASSERT(expr->lhs->type == AST_EXPRESSION_VALUE &&
     * expr->lhs->value.is_var, */
    /*        "complex left hand side of assignment not implemented"); */

    if (expr->type == AST_EXPRESSION_OPERATOR)
    {

        struct ir_value *lhs;
        if (expr->lhs->type == AST_EXPRESSION_VALUE)
        {
            lhs = ast_value_convert_ir(func, expr->lhs->value);
        }
        else if (expr->lhs->type == AST_EXPRESSION_UNARY_OPERATOR &&
                 expr->lhs->unary_operator.operator == TOKEN_STAR)
        {
            lhs = ir_generate_expr_impl(func, expr->lhs->unary_operator.expr);
            struct ir_value *rhs = ir_value_alloc_reg(func);
            ir_generate_expr(func, rhs, expr->rhs);

            ir_add_instruction(func,
                               ir_inst_alloc_op(IR_OP_STORE, lhs, rhs, NULL));

            return;
        }
        else
        {
            PANIC("expression not assignable");
        }
        ir_generate_expr(func, lhs, expr->rhs);
    }
    else if (expr->type == AST_EXPRESSION_UNARY_OPERATOR)
    {
        ir_generate_expr_impl(func, expr);
    }

    /* struct ir_instruction *result_op = IR_PROGRAM_CURRENT_INS(program); */
    /* struct ir_variable_version version = (struct ir_variable_version){ */
    /* /1* might be bad idea to take addr here *1/ */
    /* &result_op->op, result, program->current_scope_depth}; */
    /* array_macro_append(&var->values, version); */
}

void ir_generate_if_chain(struct ir_func *func, struct list *entries)
{
    /* FIXME: there should maybe be a better way of allocating labels, doing it
     * like this means that you need to change the instruction that is passed as
     * null in the program->labels array when you actually use it.
     */
    struct ir_value *end_label = ir_value_alloc_label(func, NULL);

    struct list *pos;
    list_for_each(pos, entries)
    {
        struct ast_if_chain_entry *ent =
            containerof(pos, struct ast_if_chain_entry, list);
        struct ir_value *condition = ir_value_alloc_reg(func);
        if (ent->expr != NULL)
        {
            ir_generate_expr(func, condition, ent->expr);
            func->current_scope_depth++;

            struct ir_instruction *jump_op =
                ir_inst_alloc_op(IR_OP_JZ, condition, NULL, NULL);
            ir_add_instruction(func, jump_op);

            ir_generate_block(func, &ent->block);

            ir_add_instruction(
                func, ir_inst_alloc_op(IR_OP_JMP, end_label, NULL, NULL));

            jump_op->op.two = ir_generate_label(func);

            func->current_scope_depth--;
        }
        else
        {
            ir_generate_block(func, &ent->block);
        }
    }

    /* add end_label as a label to the program */
    struct ir_instruction *current = IR_PROGRAM_CURRENT_INS(func);
    func->labels.items[end_label->label.label_num] = (struct ir_label){current};
    struct ir_instruction *label_inst =
        ir_inst_alloc_label(end_label->label.label_num);
    list_push_end(&label_inst->list, &func->instructions);
}

void ir_generate_statement(struct ir_func *func,
                           struct ast_statement *statement)
{

    switch (statement->type)
    {
    case AST_STATEMENT_EXPR:
        ir_generate_expr_assign(func, statement->expr);

        break;
    case AST_STATEMENT_IF:;
        ir_generate_if_chain(func, &statement->if_chain.entries);

        break;
    case AST_STATEMENT_WHILE:
    {

        struct ir_value *loop_start = ir_generate_label(func);
        func->current_scope_depth++;

        struct ir_value *condition = ir_value_alloc_reg(func);
        ir_generate_expr(func, condition, statement->while_statement.expr);

        struct ir_instruction *cond_jump_op =
            ir_inst_alloc_op(IR_OP_JZ, condition, NULL, NULL);
        ir_add_instruction(func, cond_jump_op);
        ir_generate_block(func, &statement->while_statement.block);

        ir_add_instruction(func,
                           ir_inst_alloc_op(IR_OP_JMP, loop_start, NULL, NULL));
        cond_jump_op->op.two = ir_generate_label(func);

        func->current_scope_depth--;
        break;
    }

    case AST_STATEMENT_FOR:
    {
        ir_generate_expr_assign(func, statement->for_statement.expr1);
        struct ir_value *start_label = ir_generate_label(func);

        struct ir_value *condition = ir_value_alloc_reg(func);
        ir_generate_expr(func, condition, statement->for_statement.expr2);

        struct ir_instruction *cond_jump_op =
            ir_inst_alloc_op(IR_OP_JZ, condition, NULL, NULL);
        ir_add_instruction(func, cond_jump_op);

        ir_generate_block(func, &statement->for_statement.block);
        ir_generate_expr_assign(func, statement->for_statement.expr3);
        ir_add_instruction(
            func, ir_inst_alloc_op(IR_OP_JMP, start_label, NULL, NULL));

        cond_jump_op->op.two = ir_generate_label(func);

        break;
    }
    case AST_STATEMENT_DECLARE:;
        struct ir_variable *var = ir_variable_alloc(statement->varname);
        ir_variable_append(func, var);
        struct ir_value *val = ir_value_alloc_reg(func);
        ir_generate_expr(func, val, statement->init_value);

        struct ir_variable_version version =
            /* taking address of op here might be stupid */
            (struct ir_variable_version){val, func->current_scope_depth};
        array_macro_append(&var->values, version);

        break;
    case AST_STATEMENT_RETURN:;
        /* TODO: there is probably a better way of doing this than
         * allocating a new register, there could be a special return value
         * register that would be automatically mapped to the architecture
         * return value */

        struct ir_value *return_dest = ir_value_alloc_reg(func);
        ir_generate_expr(func, return_dest, statement->expr);
        ir_add_instruction(
            func, ir_inst_alloc_op(IR_OP_RET, return_dest, NULL, NULL));
        break;
    }
}

void ir_value_log(struct ir_value *value, struct log_level *level)
{
    if (value == NULL)
    {
        log_level(*level, "(null)");
    }
    else
    {
        switch (value->type)
        {
        case IR_VALUE_REIGSTER:
            log_level(*level, "r(%d)", value->var.num);
            break;
        case IR_VALUE_IMMEDIATE:
            log_level(*level, "%d", value->value);
            break;
        case IR_VALUE_LABEL:
            log_multiline_start(level);
            log_level(*level, "label(");
            log_level(*level, "%d", value->label.label_num);
            log_level(*level, ")");
            log_multiline_end(level);
            break;
        }
    }
}

void ir_operation_log(struct ir_operation *op, struct log_level *level)
{
    log_multiline_start(level);

    if (op->is_phi)
    {

        log_level(*level, "PHI ");
        ir_value_log(op->phi.dest, level);
        log_level(*level, " (");
        ir_value_log(op->phi.one.reg, level);
        log_level(*level, " ");
        ir_value_log(op->phi.two.reg, level);
        log_level(*level, ")");
    }
    else
    {
        log_level(*level, "%s", ir_operation_type_str(op->type));

        log_level(*level, " ");
        ir_value_log(op->one, level);
        log_level(*level, ", ");
        ir_value_log(op->two, level);
        log_level(*level, ", ");
        ir_value_log(op->three, level);
    }
    log_level(*level, "\n");

    log_multiline_end(level);
}

void ir_instruction_log(struct log_level *level, struct ir_instruction *inst)
{
    if (inst->type == IR_INST_OPERATION)
    {
        ir_operation_log(&inst->op, level);
    }
    else if (inst->type == IR_INST_LABEL)
    {
        log_level(*level, "LABEL %d", inst->label.label_num);
        log_level(*level, "\n");
    }
    else if (inst->type == IR_INST_CALL)
    {
        log_level(*level, "CALL ");
        ir_value_log(inst->call.return_value, level);
        log_level(*level, " %s ", inst->call.function_name);
        for (size_t i = 0; i < inst->call.args.num; i++)
        {
            ir_value_log(inst->call.args.items[i], level);
            log_level(*level, " ");
        }
        log_level(*level, "\n");
    }
}

void ir_display_func(struct ir_func *func, struct log_level *level)
{
    struct list *pos;
    list_for_each(pos, &func->instructions)
    {
        struct ir_instruction *inst =
            containerof(pos, struct ir_instruction, list);
        ir_instruction_log(level, inst);
    }
    log_level(*level, "\n");
    log_multiline_end(level);
}

void ir_display(struct ir_program *program, struct log_level *level)
{
    log_multiline_start(level);
    for (size_t i = 0; i < program->functions.num; i++)
    {
        ir_display_func(program->functions.items[i], level);
    }
}

void ir_generate_block(struct ir_func *func, struct list *statements)
{
    struct list *pos;
    list_for_each(pos, statements)
    {
        ir_generate_statement(func,
                              containerof(pos, struct ast_statement, list));
    }
}

void ir_generate_ast(struct ir_program *program, struct ast *ast)
{
    struct list *pos;
    list_for_each(pos, &ast->top_statements_head)
    {
        struct ast_top_statement *statement =
            containerof(pos, struct ast_top_statement, list);
        switch (statement->type)
        {
        case AST_TOP_STATEMENT_FUNC:;
            struct ir_func *func = ir_func_alloc(statement->function);
            array_macro_append(&program->functions, func);
            ir_generate_block(func, &statement->function->block);
            break;
        default:
            PANIC("unhandled ast top statement type %d in ir", statement->type);
        }
    }
}
