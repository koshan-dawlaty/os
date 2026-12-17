
.section .text
.global _start
.type _start, @function
_start:


#ifdef CONFIG_HOST_SDL
	pop %rdi
	mov %rsp, %rsi
#endif

	push %rdi
	push %rsi
	call init_libc
	pop %rsi
	pop %rdi

	call main

	mov %eax, %edi
	call exit
	hlt
