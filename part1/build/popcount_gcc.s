	.file	"popcount_c.c"
	.intel_syntax noprefix
	.text
	.p2align 4
	.globl	popcount_c
	.type	popcount_c, @function
popcount_c:
.LFB0:
	.cfi_startproc
	endbr64
	mov	eax, 32
	xor	edx, edx
	.p2align 4,,10
	.p2align 3
.L2:
	mov	ecx, edi
	shr	edi
	and	ecx, 1
	add	edx, ecx
	sub	eax, 1
	jne	.L2
	mov	eax, edx
	ret
	.cfi_endproc
.LFE0:
	.size	popcount_c, .-popcount_c
	.ident	"GCC: (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0"
	.section	.note.GNU-stack,"",@progbits
	.section	.note.gnu.property,"a"
	.align 8
	.long	1f - 0f
	.long	4f - 1f
	.long	5
0:
	.string	"GNU"
1:
	.align 8
	.long	0xc0000002
	.long	3f - 2f
2:
	.long	0x3
3:
	.align 8
4:
