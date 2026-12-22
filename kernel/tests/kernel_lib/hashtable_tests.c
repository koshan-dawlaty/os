#include "lib/list.h"
#include <lib/hash_table.h>
#include <tests/tests.h>

struct hashtable_test_data
{
	int x;
	struct hlist list;
};

#define TABLE_BITS 4

static void add_testdata(struct hlist_head (*table)[1 << TABLE_BITS], int num)
{

	struct hashtable_test_data data = {1, HLIST_INIT()};
	hashtable_add(*table, &data.list, data.x);
}

TEST(hashtable_test_add)
{
	HASHTABLE_DEFINE(table, 4);
	for (size_t i = 0; i < 100; i++)
	{
		add_testdata(&table, i);
		add_testdata(&table, i);
	}

	struct hlist *pos;
	hashtable_for_each_key(table, pos, 1)
	{
		ASSERT_EQ(containerof(pos, struct hashtable_test_data, list)->x, 1);
	}

	TEST_OK();
}
