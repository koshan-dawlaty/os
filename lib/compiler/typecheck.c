#include <container_of.h>
#include <lib/assert.h>
#include <lib/compiler/ast.h>
#include <lib/compiler/typecheck.h>
#include <lib/hash_table.h>
#include <lib/list.h>
#include <stdlib.h>

bool typecheck_types_equal(struct typecheck_info *info,
						   struct typecheck_type *one,
						   struct typecheck_type *two)
{
	/* FIXME: expand when integer types are added */
	return true;
}

struct typecheck_type *typecheck_type_alloc(const char *name, size_t size)
{
	struct typecheck_type *type = malloc(sizeof(struct typecheck_type));

	type->name = strdup(name);
	type->size = size;
	type->hlist = HLIST_INIT();

	return type;
}

void typecheck_info_init(struct typecheck_info *info)
{
	HASHTABLE_INIT(info->functions);
	HASHTABLE_INIT(info->types);
	HASHTABLE_INIT(info->variables);

	hashtable_add(info->types, &typecheck_type_alloc("int", 4)->hlist,
				  hash_str("int"));
	hashtable_add(info->types, &typecheck_type_alloc("short", 2)->hlist,
				  hash_str("short"));
	hashtable_add(info->types, &typecheck_type_alloc("char", 1)->hlist,
				  hash_str("char"));
}

struct typecheck_var *typecheck_var_alloc(const char *name,
										  struct typecheck_type *type,
										  size_t num_pointers)
{
	struct typecheck_var *out = malloc(sizeof(struct typecheck_var));
	out->name = strdup(name);
	out->type = type;
	out->num_pointers = num_pointers;
	out->hlist = HLIST_INIT();
	return out;
}

struct typecheck_arg *typecheck_arg_alloc(const char *name,
										  struct typecheck_type *type)
{
	struct typecheck_arg *out = malloc(sizeof(struct typecheck_arg));
	out->list = LIST_INIT();
	out->name = strdup(name);
	out->type = type;
	return out;
}

struct typecheck_function *
typecheck_function_alloc(const char *name, struct typecheck_type *return_type)
{
	struct typecheck_function *out = malloc(sizeof(struct typecheck_function));
	list_init_head(&out->args_head);
	out->hlist = HLIST_INIT();
	out->name = strdup(name);
	out->return_type = return_type;
	return out;
}

struct typecheck_var *typecheck_get_var(struct typecheck_info *info,
										const char *name)

{
	struct hlist *pos;
	u32 name_hash = hash_str(name);
	hashtable_for_each_key(info->variables, pos, name_hash)
	{
		struct typecheck_var *var =
			containerof(pos, struct typecheck_var, hlist);
		if (!strcmp(name, var->name))
		{
			return var;
		}
	}
	return NULL;
}

struct typecheck_function *typecheck_get_func(struct typecheck_info *info,
											  const char *name)
{
	struct hlist *pos;
	u32 name_hash = hash_str(name);
	hashtable_for_each_key(info->functions, pos, name_hash)
	{
		struct typecheck_function *func =
			containerof(pos, struct typecheck_function, hlist);
		if (!strcmp(name, func->name))
		{
			return func;
		}
	}
	return NULL;
}

struct typecheck_type *typecheck_get_type(struct typecheck_info *info,
										  const char *name)
{
	struct hlist *pos;
	u32 name_hash = hash_str(name);
	hashtable_for_each_key(info->types, pos, name_hash)
	{
		struct typecheck_type *type =
			containerof(pos, struct typecheck_type, hlist);
		if (!strcmp(name, type->name))
		{
			return type;
		}
	}
	return NULL;
}

static void info_add_type(struct typecheck_info *info,
						  struct typecheck_type *type, const char *name)
{
	hashtable_add(info->types, &type->hlist, hash_str(name));
}

struct typecheck_type *typecheck_expr(struct typecheck_info *info,
									  struct ast_expr *expr);

struct typecheck_type *typecheck_function_call(struct typecheck_info *info,
											   struct ast_function_call *call)
{
	struct typecheck_function *func =
		typecheck_get_func(info, call->function_name);

	NOT_NULL(func, "undeclared function %s", func->name);

	struct list *call_pos = call->arguments_head.next;
	struct list *pos;
	list_for_each(pos, &func->args_head)
	{
		struct typecheck_arg *arg =
			containerof(pos, struct typecheck_arg, list);
		struct ast_function_arg *call_arg =
			containerof(call_pos, struct ast_function_arg, list);

		struct typecheck_type *passed_type =
			typecheck_expr(info, call_arg->expr);

		ASSERT(typecheck_types_equal(info, passed_type, arg->type),
			   "types %s (passed) and %s (defined) not equal",
			   passed_type->name, arg->type->name);

		call_pos = call_pos->next;
	}

	call->return_type = func->return_type;
	return func->return_type;
}

struct typecheck_type *typecheck_expr(struct typecheck_info *info,
									  struct ast_expr *expr)
{
	switch (expr->type)
	{
	case AST_EXPRESSION_VALUE:
		if (expr->value.is_var)
		{
			struct typecheck_var *var =
				typecheck_get_var(info, expr->value.varname);
			NOT_NULL(var, "undeclared variable %s", expr->value.varname);
			return var->type;
		}
		else
		{
			/* TODO: determine type from length */
			return typecheck_get_type(info, "int");
		}

		break;
	case AST_EXPRESSION_CALL:
		return typecheck_function_call(info, &expr->call);
	case AST_EXPRESSION_OPERATOR:;
		struct typecheck_type *lhs = typecheck_expr(info, expr->lhs);
		struct typecheck_type *rhs = typecheck_expr(info, expr->rhs);

		/* TODO: this won't work for pointer arithmetic */
		ASSERT(typecheck_types_equal(info, lhs, rhs),
			   "types %s and %s not equal in operator", lhs->name, rhs->name)

		struct typecheck_type *larger = rhs;
		if (lhs->size > rhs->size)
		{
			larger = lhs;
		}
		return larger;
		break;
	case AST_EXPRESSION_UNARY_OPERATOR:
		/* TODO: check if operator is reference / dereference */
		return typecheck_expr(info, expr->unary_operator.expr);
		break;
	}
}

void typecheck_statement(struct typecheck_info *info,
						 struct ast_statement *statement)
{
	switch (statement->type)
	{
	case AST_STATEMENT_EXPR:
		logd("checking expr");
		typecheck_expr(info, statement->expr);
		break;
	case AST_STATEMENT_IF:
	case AST_STATEMENT_WHILE:
	case AST_STATEMENT_FOR:
		logw("typechecking for this not implemented");
		break;
	case AST_STATEMENT_RETURN:
		logw("typechecking for this not implemented");
		typecheck_expr(info, statement->expr);
		break;
	case AST_STATEMENT_DECLARE:;
		struct typecheck_type *type =
			typecheck_get_type(info, statement->declared_type->name);
		NOT_NULL(type, "undeclared type %s", statement->declared_type->name);

		struct typecheck_var *new_var = typecheck_var_alloc(
			statement->varname, type, statement->declared_type->num_pointers);

		u32 hash = hash_str(statement->varname);
		hashtable_add(info->variables, &new_var->hlist, hash);

		if (statement->init_value != NULL)
		{
			typecheck_expr(info, statement->init_value);
		}
		break;
	}
}

void typecheck_function(struct typecheck_info *info,
						struct ast_function_declare *ast_func)
{
	struct typecheck_type *return_type =
		typecheck_get_type(info, ast_func->return_type->name);
	NOT_NULL(return_type, "unknown type:%s", ast_func->return_type->name);

	struct typecheck_function *func =
		typecheck_function_alloc(ast_func->name, return_type);
	hashtable_add(info->functions, &func->hlist, hash_str(func->name));

	struct list *pos;
	list_for_each(pos, &ast_func->args_head)
	{
		struct ast_function_arg_def *arg_def =
			containerof(pos, struct ast_function_arg_def, list);
		struct typecheck_type *arg_type =
			typecheck_get_type(info, arg_def->type->name);
		NOT_NULL(arg_type, "argument %s had invalid type of %s", arg_def->name,
				 arg_def->type->name);

		/* you could also have typecheck_get_var look at the current function
		 * arguments instead of doing this */
		struct typecheck_var *arg_var = typecheck_var_alloc(
			arg_def->name, arg_type, arg_def->type->num_pointers);

		hashtable_add(info->variables, &arg_var->hlist,
					  hash_str(arg_def->name));

		struct typecheck_arg *arg =
			typecheck_arg_alloc(arg_def->name, arg_type);
		list_push_end(&arg->list, &func->args_head);
	}

	list_for_each(pos, &ast_func->block)
	{
		struct ast_statement *statement =
			containerof(pos, struct ast_statement, list);
		typecheck_statement(info, statement);
	}
}

void typecheck_ast(struct ast *ast, struct typecheck_info *info)
{
	struct list *pos;
	list_for_each(pos, &ast->top_statements_head)
	{
		struct ast_top_statement *statement =
			containerof(pos, struct ast_top_statement, list);

		switch (statement->type)
		{
		case AST_TOP_STATEMENT_FUNC:
			typecheck_function(info, statement->function);
			break;
		case AST_TOP_STATEMENT_VAR:
		case AST_TOP_STATEMENT_TYPE:
			logw("typechecking not implemented for this");
		}
	}
}
