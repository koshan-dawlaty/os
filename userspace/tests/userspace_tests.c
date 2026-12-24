#include <errno.h>
#include <fcntl.h>
#include <lib/array.h>
#include <lib/log.h>
#include <lib/utils.h>
#include <unistd.h>

#ifndef TESTS
#define TESTS
#endif
#include <tests/tests.h>

TEST(read_valid_addr)
{
	int fd = open("/one", O_RDONLY);

	char *buf = malloc(10);
	ASSERT_GE(read(fd, buf, 10), 0);
	free(buf);

	close(fd);
	TEST_OK();
}

TEST(read_invalid_addr)
{
	int fd = open("/one", O_RDONLY);
	ASSERT_EQ(read(fd, NULL, 123), -EFAULT);
	ASSERT_EQ(read(fd, (void *)-1, 123), -EFAULT);
	ASSERT_EQ(read(fd, (void *)-1000, 123), -EFAULT);
	close(fd);
	TEST_OK();
}

TEST(write_valid_addr)
{
	int fd = open("/one", O_RDWR);
	char *buf = "abc";
	ASSERT_GE(write(fd, buf, strlen(buf)), 0);
	close(fd);
	TEST_OK();
}

TEST(write_invalid_addr)
{
	int fd = open("/one", O_RDWR);
	ASSERT_EQ(write(fd, NULL, 123), -EFAULT);
	ASSERT_EQ(write(fd, (void *)-1, 123), -EFAULT);
	ASSERT_EQ(write(fd, (void *)-1000, 123), -EFAULT);
	close(fd);
	TEST_OK();
}

int main()
{
	struct test_input input = {
		{0},
		TEST_INPUT_ONLY,
		/* TEST_INPUT_EXCLUDE, */
	};

	array_macro_append(&input.test_patterns, "*");

	test_init_output();

	tests_output_group_header("userspace tests");
	tests_run_input(&input);
	tests_output_group_end();

	execv("/bin/codegen_tests.test", (char*[]){"", NULL});

	/* FIXME: this was moved to codegen tests, but once we are able to wait on
	 * the codegen_tests process exiting, it can be moved back here, as it makes
	 * more sense here */
	/* tests_output_all_groups_end(); */
	return 0;
}
