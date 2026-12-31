/* TODO: this has to be in userspace for right now, maybe move to kernel tests?
 */

/* this is a test executable, so always run tests */
#ifndef TESTS
#define TESTS
#include <lib/utils.h>
#endif

#include <lib/assert.h>
#include <lib/compiler/ast.h>
#include <lib/compiler/codegen.h>
#include <lib/list.h>
#include <lib/log.h>
#include <tests/tests.h>

struct test_result *test_codegen_program(const char *program_str, int expected)
{

	LIST_DEFINE_HEAD(tokens);
	tokenizer_parse_tokens(program_str, &tokens);

	struct ast ast;
	ast_init(&ast);
	struct ast_error *err = ast_parse(&tokens, &ast);
	if (err != NULL)
	{
		static char buf[100];
		ast_error_to_string(err, buf, 100);
		FAIL_TEST("ast error:%s", buf);
	}

	struct typecheck_info info;
	typecheck_info_init(&info);
	typecheck_ast(&ast, &info);

	struct ir_program program = {.info = &info};
	ir_program_init(&program);
	ir_generate_ast(&program, &ast);

	struct bytecode_array code;
	codegen_init_bytecode(&code);
	codegen_generate_ir(&code, &program);
	int got = codegen_run(&code);
	ASSERT_EQ(got, expected, ", %s (%d) != %d", program_str, expected, got);

	TEST_OK();
}

#define TEST_CODEGEN_EXPR(name, expr, expected)                                \
	TEST(name)                                                                 \
	{                                                                          \
		return test_codegen_program("int main() { return" expr ";}",           \
									expected);                                 \
		TEST_OK();                                                             \
	}

TEST_CODEGEN_EXPR(test_codegen_expr1, "1 + 1", 2);
TEST_CODEGEN_EXPR(test_codegen_expr2, "2 + 3 * 4 - 6 * 2 + 5", 7);
TEST_CODEGEN_EXPR(test_codegen_expr3,
				  "  5 * 2 - (7 - 2 * 6) + 8 * (4 + 1) - 9"
				  "+ 2 + 3 * 4 - 6 * 2 + 7 + 8 * 2"
				  "- 9 * 3 + 5 + 7 * 2 - 4 * (6 - 1) + 8"
				  "+ 10 * (2 + 3 * (4 + 5)) ",
				  341);

#define TEST_CODEGEN(name, program, expected)                                  \
	TEST(name)                                                                 \
	{                                                                          \
		return test_codegen_program(program, expected);                        \
		TEST_OK();                                                             \
	}

// clang-format off
TEST_CODEGEN(codegen_test_vars, MACRO_STR(int main() {
                 int x = 10;
                 int y = 20;
                 int z = y + x;
                 return z;
             }),
             30)

TEST_CODEGEN(codegen_test_vars_assign, MACRO_STR(int main() {
                 int x = 10;
                 int y = 20;
                 y = x;
                 return y;
             }),
             10)

TEST_CODEGEN(codegen_test_vars_assign2, MACRO_STR(int main() {
                 int x = 10;
                 int y = 20;
                 int z = 30;
                 int w = x + y + z;
                 z = y;
                 int f = w + z;
                 return f;
             }),
             80)

TEST_CODEGEN(codegen_test_increment, MACRO_STR(int main() {
                 int x = 10;
				 x++;
                 return x;
             }),
             11)

TEST_CODEGEN(codegen_test_if_basic_true, MACRO_STR(int main() {
                 int x = 10;
                 if (x)
                 {
                     return 1;
                 }
                 return 2;
             }),
             1)

TEST_CODEGEN(codegen_test_if_basic_false, MACRO_STR(int main() {
			 int x = 0;
			 if (x)
			 {
				 return 1;
			 }
			 return 2;
             }),
             2)

TEST_CODEGEN(codegen_test_if_equals_true, MACRO_STR(
	int main()
	{
		 int x = 10;
		 if (x == 10)
		 {
			 return 1;
		 }
		 return 2;
	 }
),1)

TEST_CODEGEN(codegen_test_if_equals_false, MACRO_STR(
	int main()
	{
		 int x = 5;
		 if (x == 10)
		 {
			 return 1;
		 }
		 return 2;
	 }
),2)

TEST_CODEGEN(codegen_test_if_and_true, MACRO_STR(
	int main()
	{
		 int x = 5;
		 int y = 10;
		 if (x == 5 && y == 10)
		 {
			 return 1;
		 }
		 return 2;
	 }
),1)

TEST_CODEGEN(codegen_test_if_and_false1, MACRO_STR(
	int main()
	{
		 int x = 3;
		 int y = 10;
		 if (x == 5 && y == 10)
		 {
			 return 1;
		 }
		 return 2;
	 }
),2)

TEST_CODEGEN(codegen_test_if_and_false2, MACRO_STR(
	int main()
	{
		 int x = 5;
		 int y = 9;
		 if (x == 5 && y == 10)
		 {
			 return 1;
		 }
		 return 2;
	 }
),2)

/* all of the phi tests don't actually work when generating ssa,
 * ssa does not work at time of writing */
TEST_CODEGEN(codegen_test_phi_basic1, MACRO_STR(
	int main()
	{
        int y = 0;
        int x = 2;
        if (y)
        {
            x = 1;
        }
        return x;
	 }
),2)

TEST_CODEGEN(codegen_test_phi_basic2, MACRO_STR(
	int main()
	{
        int y = 1;
        int x = 2;
        if (y)
        {
            x = 1;
        }
        return x;
	 }
),1)


TEST_CODEGEN(codegen_test_while, MACRO_STR(
	int main()
	{
		int i = 0;
		while (i <= 10) {
			i = i + 1;
		}

		return i;
	 }
),11)

TEST_CODEGEN(codegen_test_nested_if, MACRO_STR(
	int main() {
		int i = 0;
		if (i <= 6) {
			if (i <= 5) {
				if (i <= 4) {
					if (i <= 3) {
						if (i <= 2) {
							if (i <= 1) {
								return 123;
							}
						} 
					} 
				} 
			}
		}
		return 456;
	}
	), 123)

TEST_CODEGEN(codegen_test_for_basic1, MACRO_STR(int main() {
        int i = 0;
        for (i = 0; i <= 10; i = i + 1)
        {
        }

        return i;
    }
	), 11)

TEST_CODEGEN(codegen_test_for_basic2, MACRO_STR(int main() {
        int i = 0;
        int j = 0;
        for (i = 0; i <= 10; i = i + 1)
        {
            j = j + 3;
        }

        return j;
    }
	), 33)

TEST_CODEGEN(codegen_test_for_plus_plus, MACRO_STR(int main() {
        int i = 0;
        int j = 0;
        for (i = 0; i <= 10; i++)
        {
            j = j + 3;
        }

        return j;
	}
	), 33)

TEST_CODEGEN(codegen_test_stack_addr_read, MACRO_STR(int main() {
        int x = 123;
        int *ptr = &x;
        int value = *ptr;

        return value;
    }
	), 123)

TEST_CODEGEN(codegen_test_stack_addr_write, MACRO_STR(int main() {
        int x = 456;
        int *ptr = &x;
        *ptr = 123;

        return x;
    }
	), 123)

TEST_CODEGEN(codegen_test_stack_addr_read_write, MACRO_STR(int main() {
        int x = 456;
        int *ptr = &x;
        *ptr = 123;

        return x + *ptr;
    }
	), 123 + 123)

TEST_CODEGEN(codegen_test_if_then_else1, MACRO_STR(int main() {

		int num = 2;
		if (num <= 3) {
			return 3;
		} else {
			return 123;
		}
    }
	), 3)

TEST_CODEGEN(codegen_test_if_then_else2, MACRO_STR(int main() {

		int num = 10;
		if (num <= 3) {
			return 3;
		}
		else {
			return 123;
		}
    }
	), 123)

TEST_CODEGEN(codegen_test_if_then_elseif1, MACRO_STR(int main() {

		int num = 1;
		if (num <= 3) {
			return 3;
		}
		else if (num <= 5) {
			return 123;
		}
		else {
			return 456;
		}
    }
	), 3)

TEST_CODEGEN(codegen_test_if_then_elseif2, MACRO_STR(int main() {

		int num = 4;
		if (num <= 3) {
			return 3;
		}
		else if (num <= 5) {
			return 123;
		}
		else {
			return 456;
		}
    }
	), 123)

TEST_CODEGEN(codegen_test_if_then_elseif3, MACRO_STR(int main() {

		int num = 10;
		if (num <= 3) {
			return 3;
		}
		else if (num <= 5) {
			return 123;
		}
		else {
			return 456;
		}
    }
	), 456)

TEST_CODEGEN(codegen_test_if_lessequal1, MACRO_STR(int main() {

		int num = 10;
		if (num <= 3) {
			return 3;
		}
		return 4;
    }
	), 4)

TEST_CODEGEN(codegen_test_if_lessequal2, MACRO_STR(int main() {

		int num = 3;
		if (num <= 3) {
			return 3;
		}
		return 4;
    }
	), 3)


TEST_CODEGEN(codegen_test_if_less1, MACRO_STR(int main() {

		int num = 10;
		if (num < 3) {
			return 3;
		}
		return 4;
    }
	), 4)

TEST_CODEGEN(codegen_test_if_less2, MACRO_STR(int main() {

		int num = 2;
		if (num < 3) {
			return 3;
		}
		return 4;
    }
	), 3)

TEST_CODEGEN(codegen_test_if_greater_equal1, MACRO_STR(int main() {

		int num = 3;
		if (num >= 3) {
			return 3;
		}
		return 4;
    }
	), 3)
TEST_CODEGEN(codegen_test_if_greater_equal2, MACRO_STR(int main() {

		int num = 2;
		if (num >= 3) {
			return 3;
		}
		return 4;
    }
	), 4)

TEST_CODEGEN(codegen_test_if_greater1, MACRO_STR(int main() {

		int num = 4;
		if (num > 3) {
			return 3;
		}
		return 4;
    }
	), 3)
TEST_CODEGEN(codegen_test_if_greater2, MACRO_STR(int main() {

		int num = 2;
		if (num > 3) {
			return 3;
		}
		return 4;
    }
	), 4)

TEST_CODEGEN(codegen_test_if_or1, MACRO_STR(int main() {

        int x = 0;
        int y = 1;
        if (x || y )
        {
            return 1;
        }
        return 2;
    }
	), 1)

TEST_CODEGEN(codegen_test_if_or2, MACRO_STR(int main() {

        int x = 1;
        int y = 1;
        if (x || y )
        {
            return 1;
        }
        return 2;
    }
	), 1)

TEST_CODEGEN(codegen_test_if_or3, MACRO_STR(int main() {

        int x = 1;
        int y = 0;
        if (x || y )
        {
            return 1;
        }
        return 2;
    }
	), 1)

TEST_CODEGEN(codegen_test_if_or4, MACRO_STR(int main() {

        int x = 0;
        int y = 0;
        if (x || y )
        {
            return 1;
        }
        return 2;
    }
	), 2)

TEST_CODEGEN(codegen_test_or_expr1, MACRO_STR(int main() {
	
        return 1 || 0;
    }
	), 1)

TEST_CODEGEN(codegen_test_or_expr2, MACRO_STR(int main() {

        return 0 || 0;
    }
	), 0)

TEST_CODEGEN(codegen_test_and_expr1, MACRO_STR(int main() {
        return 0 && 1;
    }
	), 0)

TEST_CODEGEN(codegen_test_and_expr2, MACRO_STR(int main() {
        return 1 && 1;
    }
	), 1)

TEST_CODEGEN(codegen_test_or_and_expr1, MACRO_STR(int main() {
        return 1 || 0 && 1;
    }
	), 1)

TEST_CODEGEN(codegen_test_function1, MACRO_STR(
	int f() { return 3; }

	int main() {
        return f() + 4;
    }
	), 7)
TEST_CODEGEN(codegen_test_function2, MACRO_STR(
	int f() {
		return 3;
	}
	
	int g() {
	return 6;
	}

	int main() {
        return g() + f() + 4;
    }
	), 13)

TEST_CODEGEN(codegen_test_function_args1, MACRO_STR(
	int f(int x) { return x + 3; }

	int main() {
        return f(5) + 4;
    }
	), 12)

TEST_CODEGEN(codegen_test_function_args2, MACRO_STR(
	int iterate(int times) {
		int i = 0;
		int c = 4;
		for (i = 0; i < times; i++) {
			c = c + i;	
		}
		return c;
	}
	int main() {
        return iterate(5);
    }
	), 14)

TEST_CODEGEN(codegen_test_function_args3, MACRO_STR(
	int sub(int x, int y) {
		return x - y;
	}
	int main() {
        return sub(13, 4);
    }
	), 9)

TEST_CODEGEN(codegen_test_function_args4, MACRO_STR(
	int f(int x, int y, int z) {
		return x - y + z;
	}
	int main() {
        return f(10, 3, 5);
    }
	), 12)

/* FIXME: for the next tests it shouldl actually be an unsigned char but right now all types are unsigned */
TEST_CODEGEN(codegen_test_char_limit_255, MACRO_STR(
	int main() {
       	char x = 256; 
		return x;
    }
	), 0)

/* TODO: maybe make a test for the actual int limit? */
TEST_CODEGEN(codegen_test_int_limit_not_255, MACRO_STR(
	int main() {
       	int x = 256; 
		return x;
    }
	), 256)

// clang-format on
//
int main()
{
	struct test_input input = {
		{0},
		TEST_INPUT_ONLY,
		/* TEST_INPUT_EXCLUDE, */
	};

	array_macro_append(&input.test_patterns, "*");

	test_init_output();

	tests_output_group_header("codegen tests");
	tests_run_input(&input);
	tests_output_group_end();

	tests_output_all_groups_end();
	return 0;
}
