#ifndef STDINT_H
#define STDINT_H

typedef char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef long long int64_t;

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long long uint64_t;

#ifdef CONFIG_x86_32
typedef uint32_t uintptr_t;
#else
/* FIXME: should not assume 64 bit */
typedef uint64_t uintptr_t;
#endif

typedef long long uintmax_t;
typedef unsigned long long intmax_t;

typedef unsigned int uint;

#endif
