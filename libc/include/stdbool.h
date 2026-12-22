#ifndef STDBOOL_H
#define STDBOOL_H

#if !defined(__cplusplus) && !(defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L)
typedef _Bool bool;
#define true 1
#define false 0
#endif

#endif
