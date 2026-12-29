
#ifndef COMPILER_TYPECHECK_H
#define COMPILER_TYPECHECK_H

#include <lib/hash_table.h>

struct typecheck_type
{
	size_t size;

	char *name;
	struct hlist hlist;
};

struct typecheck_var
{
	char *name;
	struct typecheck_type *type;
	size_t num_pointers;
	struct hlist hlist;
};

struct typecheck_arg
{
	struct typecheck_type *type;
	char *name;
	struct list list;
};

struct typecheck_function
{
	struct list args_head;
	struct typecheck_type *return_type;
	char *name;

	struct hlist hlist;
};

struct typecheck_info
{
	HASHTABLE_DECLARE(types, 4);
	HASHTABLE_DECLARE(variables, 4);
	HASHTABLE_DECLARE(functions, 4);
};

void typecheck_info_init(struct typecheck_info *info);

struct typecheck_var *typecheck_get_var(struct typecheck_info *info,
										const char *name);
struct typecheck_function *typecheck_get_func(struct typecheck_info *info,
											  const char *name);
struct typecheck_type *typecheck_get_type(struct typecheck_info *info,
										  const char *name);

/* this would cause recursive include if it was higher */
#include <lib/compiler/ast.h>
void typecheck_ast(struct ast *ast, struct typecheck_info *info);

#endif
