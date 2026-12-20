.globl syscall_handler_asm
.type syscall_handler_asm, @function
syscall_handler_asm:

	push %eax
	push %gs
	push %fs
	
	push %ebp
	push %edi
	push %esi
	push %edx
	push %ecx
	push %ebx
	push %esp

	push %esp

	sti
	call syscall_handler
	add $4, %esp
	add $4, %esp

	pop %ebx
	pop %ecx
	pop %edx
	pop %esi
	pop %edi
	pop %ebp

	# add $4, %esp

	pop %fs
	pop %gs

	add $4, %esp



	iret              
	
.globl syscall_handler_page_fault_stub
.type syscall_handler_page_fault_stub, @function
syscall_handler_page_fault_stub:
	mov %edi, %esp
	# add $8, %rsp

	pop %ebx
	pop %ecx
	pop %edx
	pop %esi
	pop %edi
	pop %ebp

	pop %fs
	pop %gs
	add $4, %esp

	mov $-14, %eax

	iret
