	! Simple C startup strap
	!
	! Saves the caller's registers, enables cache and calls main.
	! When main returns (or crt0_exit is called), goes back to the
	! caller if there is one (EXIT syscall under dcload), else keeps
	! the last picture.
	!


	.globl	start
	.globl	_crt0_exit

	.text

start:
	! First, make sure to run in the P2 area
	mov.l	setup_cache_addr,r0
	mov.l	p2_mask,r1
	or	r1,r0
	jmp	@r0
	nop
setup_cache:
	! Save pr, r15 and the callee-saved r8-r14 of the caller,
	! through P2 so the cache invalidation below cannot lose them
	mov.l	saved_regs_p2,r2
	sts	pr,r3
	mov.l	r3,@r2
	mov.l	r15,@(4,r2)
	mov.l	r14,@(8,r2)
	mov.l	r13,@(12,r2)
	mov.l	r12,@(16,r2)
	mov.l	r11,@(20,r2)
	mov.l	r10,@(24,r2)
	mov.l	r9,@(28,r2)
	mov.l	r8,@(32,r2)
	! Write back the caller's dirty operand cache lines before the
	! invalidation: writing an address array entry writes it back
	! first (512 entries of 32 bytes, 16 KB operand cache)
	mov.l	oc_array,r2
	mov.w	oc_entries,r3
	mov	#0,r4
oc_flush:
	mov.l	r4,@r2
	dt	r3
	bf/s	oc_flush
	add	#32,r2
	! Now that we are in P2, it's safe
	! to enable the cache
	mov.l	ccr_addr,r0
	mov.w	ccr_data,r1
	mov.l	r1,@r0
	! After changing CCR, eight instructions
	! must be executed before it's safe to enter
	! a cached area such as P1
	mov.l	main_addr,r0	! 1
	mov	#0,r1		! 2
	nop			! 3
	nop			! 4
	nop			! 5
	nop			! 6
	nop			! 7
	nop			! 8
	jsr	@r0		! go (jsr instead of jmp: we come back here)
	mov	r1,r0
	bra	back_to_caller	! main returned: keep its r0
	nop

	! void crt0_exit(void): leaves from anywhere, returns 0 to the caller
_crt0_exit:
	mov	#0,r0
back_to_caller:
	! Under dcload, call its EXIT syscall (15) so dc-tool ends too,
	! as KOS startup.S does; it does not come back
	mov	r0,r5		! exit code
	mov.l	dcload_magic_addr,r1
	mov.l	@r1,r1
	mov.l	dcload_magic_value,r2
	cmp/eq	r1,r2
	bf	no_dcload
	mov.l	dcload_syscall,r1
	mov.l	@r1,r1
	jsr	@r1
	mov	#15,r4
no_dcload:
	mov	r5,r0
	mov.l	saved_regs,r1
	mov.l	@r1,r2
	tst	r2,r2
	bt	hang		! pr was 0: nothing to return to
	mov.l	@(4,r1),r15
	mov.l	@(8,r1),r14
	mov.l	@(12,r1),r13
	mov.l	@(16,r1),r12
	mov.l	@(20,r1),r11
	mov.l	@(24,r1),r10
	mov.l	@(28,r1),r9
	mov.l	@(32,r1),r8
	lds	r2,pr
	rts
	nop
	! No caller: keep the last picture on screen
hang:
	bra	hang
	nop

	! Empty __main: the GCC 2 output (intro.s) still calls it
	.globl	___main
___main:
	rts
	nop

	.align	4
p2_mask:
	.long	0xa0000000
setup_cache_addr:
	.long	setup_cache
main_addr:
	.long	_main
ccr_addr:
	.long	0xff00001c
oc_array:
	.long	0xf4000000
dcload_magic_addr:
	.long	0x8c004004
dcload_magic_value:
	.long	0xdeadbeef
dcload_syscall:
	.long	0x8c004008
saved_regs:
	.long	caller_regs
saved_regs_p2:
	.long	caller_regs + 0x20000000
ccr_data:
	.word	0x090d
oc_entries:
	.word	512

	.data
	.align	4
	! pr, r15, r14 ... r8 of the caller
caller_regs:
	.long	0, 0, 0, 0, 0, 0, 0, 0, 0

	.end
