#ifndef COMPILER_TYPECHECK_H
#define COMPILER_TYPECHECK_H

#include <lib/compiler/ast.h>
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

void typecheck_ast(struct ast *ast, struct typecheck_info *info);
void typecheck_info_init(struct typecheck_info *info);

#endif
