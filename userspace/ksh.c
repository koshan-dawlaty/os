#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <init.h>
#include <lib/array.h>
#include <lib/log.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syscall.h>
#include <unistd.h>

char current_dir[100];

void print_prompt()
{
	printf("\n %s > ", current_dir);
}

int main()
{

	getcwd(current_dir, sizeof(current_dir));
	print_prompt();

	arr_str_t input = arr_str_init();

	while (1)
	{
		char c = getchar();

		if (c == '\n')
		{
			array_macro_append(&input, 0);

			char *s = strtok(input.items, " ");
			/* it might be a good idea to make structs for arrays of common
			 * things like this in lib/array.h */
			struct
			{
				char **items;
				size_t capacity;
				size_t num;
			} args;
			ARRAY_MACRO_INIT(args);

			size_t i = 0;
			while (s != NULL)
			{
				array_macro_append(&args, s);
				s = strtok(NULL, " ");
			}

			array_macro_append(&args, NULL);

			if (!strcmp(args.items[0], "cd"))
			{
				if (args.items[1] != NULL)
				{
					int retval = chdir(args.items[1]);
					if (retval != 0)
					{
						printf("cant cd, err:%s\n", strerror(retval));
					}
				}
				else
				{
					printf("not enough arguments\n");
				}
				getcwd(current_dir, sizeof(current_dir));
				print_prompt();
			}
			else
			{
				char *program = strdup(args.items[0]);
				const char *bin_dir = "/bin/";
				char *full_path =
					calloc(strlen(program) + strlen(bin_dir) + 1, 1);

				strcat(full_path, bin_dir);
				strcat(full_path, program);

				int err = execv(full_path, args.items);
				if (err < 0)
				{
					printf("could not execute\nerror:%s", strerror(err));
				}
				/* TODO: this should have a way of waiting for the process to
				 * exit */
				sleep(2);
				print_prompt();
			}
			array_macro_free(&input);
			ARRAY_MACRO_INIT(input);
			continue;
		}

		if (c == '\b' && input.num != 0)
		{
			array_macro_remove_end(&input);
		}
		else
		{
			array_macro_append(&input, c);
		}
	}
}
