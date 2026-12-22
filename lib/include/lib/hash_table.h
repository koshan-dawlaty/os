#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <lib/list.h>
#include <types.h>

/* took these from linux kernel linux/hash.h */
#define GOLDEN_RATIO_HASH_64 0x61C8864680B583EB
#define GOLDEN_RATIO_HASH_32 0x61C88647

static inline u32 hash_u64(u64 val, uint bits)
{
	return (val * GOLDEN_RATIO_HASH_64) >> (64 - bits);
}
#define HASH_VALUE(val, bits) hash_u64(val, bits)

#define HASHTABLE_DEFINE(name, bits)                                           \
	struct hlist_head name[1 << bits] = {[0 ...(1 << bits) - 1] =              \
											 HLIST_HEAD_INIT()}

#define HASHTABLE_SIZE(name) (sizeof(name) / sizeof(struct hlist_head))
#define HASHTABLE_BITS(name) 31 - __builtin_clz(HASHTABLE_SIZE(name))

#define HASHTABLE_AT(table, key) table[HASH_VALUE(key, HASHTABLE_BITS(table))]

#define hashtable_add(table, value, key)                                       \
	hlist_push(&HASHTABLE_AT(table, key), value);

#define hashtable_for_each(table, index, pos)                                  \
	for (index = 0; index < HASHTABLE_SIZE(table); index++)                    \
	{                                                                          \
		hashtable_for_each_index(table, pos, index)                            \
	}

#define hashtable_for_each_index(table, pos, index)                            \
	hlist_for_each(pos, table[index])

#define hashtable_for_each_key(table, pos, key)                                \
	hashtable_for_each_index(table, pos, HASH_VALUE(key, HASHTABLE_BITS(table)))

#endif
