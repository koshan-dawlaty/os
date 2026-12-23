#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <lib/list.h>
#include <string.h>
#include <types.h>

/* took these from linux kernel linux/hash.h */
#define GOLDEN_RATIO_HASH_64 0x61C8864680B583EB
#define GOLDEN_RATIO_HASH_32 0x61C88647

/* this is supposed to be jenkins one at a time hash, it might be implemented
 * wrong, or it might not be the best / right hash function for a hash table */
static inline u32 hash_bytes(const u8 *value, size_t len)
{
	u32 out = 0;
	for (size_t i = 0; i < len; i++)
	{
		out += value[i];
		out += out << 10;
		out ^= out >> 6;
	}
	out += out << 3;
	out ^= out >> 11;
	out += out << 15;

	return out;
}
static inline u32 hash_str(const char *value)
{
	return hash_bytes((u8 *)value, strlen(value));
}

static inline u32 hash_u64(u64 val, uint bits)
{
	return (val * GOLDEN_RATIO_HASH_64) >> (64 - bits);
}
#define HASH_VALUE(val, bits) hash_u64(val, bits)

#define HASHTABLE_DEFINE(name, bits)                                           \
	struct hlist_head name[1 << bits] = {[0 ...(1 << bits) - 1] =              \
											 HLIST_HEAD_INIT()}

#define HASHTABLE_INIT(table) (memset(table, 0, sizeof(table)))

#define HASHTABLE_DECLARE(name, bits) struct hlist_head name[1 << bits]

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
