#include "unistd.h"
#include <fcntl.h>
#include <lib/array.h>
#include <lib/assert.h>
#include <lib/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct asm_instruction
{
	const char *opcode_str;

	union
	{
		struct
		{
			struct
			{
				u8 opcode_num;
				/* currently unused */
				bool regs_only;
			} regs;

			struct
			{
				u8 opcode_num;
				/* currently unused */
				bool imm_only;
			} imm;
		};

		struct
		{
			u8 opcode_num;
		} no_args;
	};

	u8 max_args;
};

const struct asm_instruction instructions[] = {
	{
		"ret",
		.no_args = {0xFE},
		.max_args = 0,
	},
	{
		"add",
		.regs = {0, false},
		.imm = {0, false},
		.max_args = 3,
	},
	{
		"mov",
		.regs = {1, false},
		.imm = {1, false},
		.max_args = 2,
	},
	{
		"sub",
		.regs = {2, false},
		.imm = {2, false},
		.max_args = 3,
	},
};

const struct asm_instruction *lookup_instruction(const char *opcode_str)
{
	for (size_t i = 0; i < sizeof(instructions) / sizeof(instructions[0]); i++)
	{
		if (!strcmp(instructions[i].opcode_str, opcode_str))
		{
			return &instructions[i];
		}
	}
	return NULL;
}

struct asm_code
{
	u32 *items;
	size_t num;
	size_t capacity;
};

struct asm_argument
{
	union
	{
		ptr_t immediate;
		u8 reg;
	};

	enum asm_value_type
	{
		ASM_TYPE_IMMEDIATE,
		ASM_TYPE_REGISTER,
	} type;
};

/* maybe make, or find if it exists a standard library function for something
 * similar to this */
/* passing a pointer to the number of bytes used here is kind of stupid */
int str_to_int_limited(const char *str, size_t *bytes_used)
{
	size_t num = 0;
	size_t i = 0;
	while (str[i] >= '0' && str[i] <= '9')
	{
		num *= 10;
		num += str[i] - '0';

		i++;
	}

	*bytes_used += i;
	return num;
}

#define MAX_OPCODE_LEN 4

size_t asm_parse_argument(const char *str, struct asm_argument *arg)
{

	size_t bytes_used = 0;
	switch (*str)
	{
	case '$':
		bytes_used++;
		arg->type = ASM_TYPE_IMMEDIATE;
		arg->immediate = str_to_int_limited(str + 1, &bytes_used);
		break;
	case '%':
		bytes_used++;
		arg->type = ASM_TYPE_REGISTER;
		arg->reg = str_to_int_limited(str + 1, &bytes_used);
		break;

	default:
		PANIC("unknown start of value %c", *str);
	}
	return bytes_used;
}

/* FIXME: this is copied from the compiler codegen for this architecture, in
 * codegen_test123.c */
void asm_append_reg_instruction(struct asm_code *code, u8 opcode, u8 reg1,
								u8 reg2, u8 reg3)
{
	u32 instruction = opcode | (reg1 << 6) | (reg2 << 11) | (reg3 << 16);
	array_macro_append(code, instruction);
}

void asm_append_imm_instruction(struct asm_code *code, u8 opcode, u8 dest,
								u8 src, u16 immediate)
{
	u32 instruction =
		(opcode) | ((src) << 6) | ((dest) << 11) | (immediate << 16);
	array_macro_append(code, instruction);
}

size_t skip_spaces(const char *str)
{
	size_t i = 0;
	while (str[i] == ' ' || str[i] == '\t')
	{
		i++;
	}
	return i;
}

size_t assemble_instruction_args(const char *str, struct asm_code *code,
								 const struct asm_instruction *inst)
{
	size_t i = 0;
	struct asm_argument arg1;
	i += asm_parse_argument(str + i, &arg1);
	ASSERT(arg1.type != ASM_TYPE_IMMEDIATE, "can't have immediate as dest");

	i += skip_spaces(str + i);
	struct asm_argument arg2;
	i += asm_parse_argument(str + i, &arg2);

	if (arg2.type == ASM_TYPE_IMMEDIATE)
	{

		ASSERT(inst->max_args >= 2, "need another register for the immediate "
									"version of this instruction");

		asm_append_imm_instruction(code, inst->imm.opcode_num, arg1.reg, 0,
								   arg2.immediate);
	}
	else if (arg2.type == ASM_TYPE_REGISTER)
	{
		if (inst->max_args == 2)
		{
			asm_append_reg_instruction(code, inst->imm.opcode_num, arg1.reg, 0,
									   arg2.reg);
		}
		else
		{
			i += skip_spaces(str + i);
			struct asm_argument arg3;
			i += asm_parse_argument(str + i, &arg3);

			if (arg3.type == ASM_TYPE_IMMEDIATE)
			{
				asm_append_imm_instruction(code, inst->imm.opcode_num, arg1.reg,
										   arg2.reg, arg3.immediate);
			}
			else
			{
				asm_append_reg_instruction(code, inst->imm.opcode_num, arg1.reg,
										   arg2.reg, arg3.reg);
			}
		}
	}
	else
	{
		PANIC("unknown enum value %d", arg2.type);
	}
	return i;
}

size_t assemble_instruction(const char *str, struct asm_code *code)
{
	char opcode_str[MAX_OPCODE_LEN] = {0};
	size_t i = 0;
	while (str[i] != '\n' && str[i] != ' ' && str[i])
	{
		ASSERT(i < MAX_OPCODE_LEN, "opcode too long");
		opcode_str[i] = str[i];

		i++;
	}
	const struct asm_instruction *inst = lookup_instruction(opcode_str);
	NOT_NULL(inst, "instruction name %s was null str is:%s", opcode_str, str);

	if (inst->max_args == 0)
	{
		asm_append_reg_instruction(code, inst->no_args.opcode_num, 0, 0, 0);
	}
	else
	{
		i += skip_spaces(str + i);
		i += assemble_instruction_args(str + i, code, inst);
	}

	return i;
}

void assemble_program(const char *str, struct asm_code *code)
{
	while (*str != 0)
	{
		str += assemble_instruction(str, code);
		str++;
	}
}

void log_program(struct asm_code *code, struct log_level *level)
{
	log_multiline_start(level);
	log_level(*level, "\n");
	for (size_t i = 0; i < code->num; i++)
	{
		log_level(*level, "%p\n", code->items[i]);
	}
	log_level(*level, "\n");
	log_multiline_end(&LOG_DEBUG);
}

int main(int argc, char *argv[])
{

	struct asm_code code = {0};
	if (argc <= 1)
	{
		// clang-format off
        assemble_program(
				"mov %1 $123\n"
				"add %1 %2 $123\n"
				"add %1 %2 %3\n"
				"ret\n"
				, &code);
		// clang-format on
	}
	else
	{
		int fd = open(argv[1], O_RDONLY);

		size_t read_size = 10;
		size_t buf_len = read_size;
		char *buf = malloc(buf_len);
		size_t buf_offset = 0;
		size_t bytes_read;
		while ((bytes_read = read(fd, buf + buf_offset, read_size)) >=
			   read_size)
		{
			buf_len += read_size;
			buf_offset += read_size;
			buf = realloc(buf, buf_len);
		}

		buf[buf_offset + bytes_read] = 0;

		assemble_program(buf, &code);
		if (argc > 2)
		{
			int output = open(argv[2], O_RDWR);
			for (size_t i = 0; i < code.num; i++)
			{
				char num_str[9] = {};
				int len = snprintf(num_str, sizeof(num_str), "%x\n", code.items[i]);
				logd("writing %s, %d bytes", num_str, len);
				write(output, num_str, len);
			}
			write(output, 0, 1);
		}
	}
	log_program(&code, &LOG_INFO);
	return 0;
}
