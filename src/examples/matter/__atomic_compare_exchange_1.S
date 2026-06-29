.text
.global __atomic_compare_exchange_1
__atomic_compare_exchange_1:
	fence
	lbu     a6,0(a1)
	andi    a7,a0,-4
	li      a3,255
	bfoz    a0,a0,3,4
	lw      a5,0(a7)
	sll     a3,a3,a0
	sll     a6,a6,a0
	sll     a2,a2,a0
.L4:
	not     a4,a3
	and     a4,a4,a5
	and     t1,a3,a5
	or      a4,a4,a2
	bne     t1,a6,.L7
.L0:
	fence
	lr.w    t1,(a7)
	bne     t1,a5,.L1
	sc.w    t3,a4,(a7)
	bnez    t3,.L0
.L1:
	sub     a4,t1,a5
	mv      a5,t1
	bnez    a4,.L4
	fence
	li      a0,1
	ret
.L7:
	srl     a5,a5,a0
	sb      a5,0(a1)
	fence
	li      a0,0
	ret
