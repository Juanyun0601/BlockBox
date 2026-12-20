	.file	"main.cpp"
	.text
	.section	.text$_ZSt23__is_constant_evaluatedv,"x"
	.linkonce discard
	.globl	_ZSt23__is_constant_evaluatedv
	.def	_ZSt23__is_constant_evaluatedv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt23__is_constant_evaluatedv
_ZSt23__is_constant_evaluatedv:
.LFB1:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
	.align 8
_ZL30QVarLengthArrayDefaultPrealloc:
	.quad	256
	.align 8
_ZN9QtPrivateL12MaxAllocSizeE:
	.quad	9223372036854775807
	.section	.text$_ZN18QMessageLogContextC1EPKciS1_S1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN18QMessageLogContextC1EPKciS1_S1_
	.def	_ZN18QMessageLogContextC1EPKciS1_S1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN18QMessageLogContextC1EPKciS1_S1_
_ZN18QMessageLogContextC1EPKciS1_S1_:
.LFB344:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movl	%r8d, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	16(%rbp), %rax
	movl	$2, (%rax)
	movq	16(%rbp), %rax
	movl	32(%rbp), %edx
	movl	%edx, 4(%rax)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, 8(%rax)
	movq	16(%rbp), %rax
	movq	40(%rbp), %rdx
	movq	%rdx, 16(%rax)
	movq	16(%rbp), %rax
	movq	48(%rbp), %rdx
	movq	%rdx, 24(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
.LC0:
	.ascii "default\0"
	.section	.text$_ZN14QMessageLoggerC1EPKciS1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QMessageLoggerC1EPKciS1_
	.def	_ZN14QMessageLoggerC1EPKciS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QMessageLoggerC1EPKciS1_
_ZN14QMessageLoggerC1EPKciS1_:
.LFB353:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movl	%r8d, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	16(%rbp), %rax
	movq	40(%rbp), %r9
	movl	32(%rbp), %r8d
	movq	24(%rbp), %rdx
	leaq	.LC0(%rip), %rcx
	movq	%rcx, 32(%rsp)
	movq	%rax, %rcx
	call	_ZN18QMessageLogContextC1EPKciS1_S1_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZnwyPv,"x"
	.linkonce discard
	.globl	_ZnwyPv
	.def	_ZnwyPv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZnwyPv
_ZnwyPv:
.LFB719:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZdlPvS_,"x"
	.linkonce discard
	.globl	_ZdlPvS_
	.def	_ZdlPvS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZdlPvS_
_ZdlPvS_:
.LFB721:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZStanSt12memory_orderSt23__memory_order_modifier,"x"
	.linkonce discard
	.globl	_ZStanSt12memory_orderSt23__memory_order_modifier
	.def	_ZStanSt12memory_orderSt23__memory_order_modifier;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZStanSt12memory_orderSt23__memory_order_modifier
_ZStanSt12memory_orderSt23__memory_order_modifier:
.LFB1009:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movl	16(%rbp), %edx
	movl	24(%rbp), %eax
	andl	%edx, %eax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6atomicIiEC1Ei,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt6atomicIiEC1Ei
	.def	_ZNSt6atomicIiEC1Ei;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6atomicIiEC1Ei
_ZNSt6atomicIiEC1Ei:
.LFB1209:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movq	%rax, %rcx
	call	_ZNSt13__atomic_baseIiEC2Ei
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QAtomicIntC1Ei,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QAtomicIntC1Ei
	.def	_ZN10QAtomicIntC1Ei;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QAtomicIntC1Ei
_ZN10QAtomicIntC1Ei:
.LFB1440:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movq	%rax, %rcx
	call	_ZN14QAtomicIntegerIiEC2Ei
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN3q2021is_constant_evaluatedEv,"x"
	.linkonce discard
	.globl	_ZN3q2021is_constant_evaluatedEv
	.def	_ZN3q2021is_constant_evaluatedEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN3q2021is_constant_evaluatedEv
_ZN3q2021is_constant_evaluatedEv:
.LFB2379:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	qt_version_tag_6_11_used
	.section	.qtversion,"dr"
	.linkonce same_size
	.align 16
qt_version_tag_6_11_used:
	.quad	__imp_qt_version_tag_6_11
	.quad	396033
	.section .rdata,"dr"
_ZN9QtPrivateL23LegacyUncomparableValueE:
	.byte	-127
	.section	.text$_ZNSt9_Any_data9_M_accessEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt9_Any_data9_M_accessEv
	.def	_ZNSt9_Any_data9_M_accessEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessEv
_ZNSt9_Any_data9_M_accessEv:
.LFB2636:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt9_Any_data9_M_accessEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt9_Any_data9_M_accessEv
	.def	_ZNKSt9_Any_data9_M_accessEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt9_Any_data9_M_accessEv
_ZNKSt9_Any_data9_M_accessEv:
.LFB2637:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt14_Function_baseD2Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt14_Function_baseD2Ev
	.def	_ZNSt14_Function_baseD2Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_baseD2Ev
_ZNSt14_Function_baseD2Ev:
.LFB2652:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	testq	%rax, %rax
	je	.L20
	movq	16(%rbp), %rax
	movq	16(%rax), %r9
	movq	16(%rbp), %rdx
	movq	16(%rbp), %rax
	movl	$3, %r8d
	movq	%rax, %rcx
	call	*%r9
.L20:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.def	__gxx_personality_seh0;	.scl	2;	.type	32;	.endef
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA2652:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE2652-.LLSDACSB2652
.LLSDACSB2652:
.LLSDACSE2652:
	.section	.text$_ZNSt14_Function_baseD2Ev,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZNKSt14_Function_base8_M_emptyEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt14_Function_base8_M_emptyEv
	.def	_ZNKSt14_Function_base8_M_emptyEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt14_Function_base8_M_emptyEv
_ZNKSt14_Function_base8_M_emptyEv:
.LFB2654:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	testq	%rax, %rax
	sete	%al
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZL18__gthread_active_pv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZL18__gthread_active_pv
_ZL18__gthread_active_pv:
.LFB4430:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv
	.def	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv
_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv:
.LFB4550:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$112, %rsp
	.seh_stackalloc	112
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movb	$1, -1(%rbp)
	movb	$1, -2(%rbp)
	movb	$1, -3(%rbp)
	movl	$32, -8(%rbp)
	movl	$32, -12(%rbp)
	movabsq	$4294967297, %rax
	movq	%rax, -24(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, -32(%rbp)
	movq	-32(%rbp), %rax
	movq	(%rax), %rdx
	movabsq	$4294967297, %rax
	cmpq	%rax, %rdx
	sete	%al
	testb	%al, %al
	je	.L26
	movq	16(%rbp), %rax
	movl	$0, 8(%rax)
	movq	16(%rbp), %rax
	movl	8(%rax), %edx
	movq	16(%rbp), %rax
	movl	%edx, 12(%rax)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	addq	$16, %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	*%rdx
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	addq	$24, %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	*%rdx
	jmp	.L25
.L26:
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, -40(%rbp)
	movl	$-1, -44(%rbp)
	call	_ZL18__gthread_active_pv
	testl	%eax, %eax
	sete	%al
	testb	%al, %al
	je	.L29
	movq	-40(%rbp), %rax
	movq	%rax, -56(%rbp)
	movl	-44(%rbp), %eax
	movl	%eax, -60(%rbp)
	movq	-56(%rbp), %rax
	movl	(%rax), %eax
	movl	%eax, -64(%rbp)
	movq	-56(%rbp), %rax
	movl	(%rax), %edx
	movl	-60(%rbp), %eax
	addl	%eax, %edx
	movq	-56(%rbp), %rax
	movl	%edx, (%rax)
	movl	-64(%rbp), %eax
	jmp	.L31
.L29:
	movq	-40(%rbp), %rax
	movq	%rax, -72(%rbp)
	movl	-44(%rbp), %eax
	movl	%eax, -76(%rbp)
	movl	-76(%rbp), %edx
	movq	-72(%rbp), %rax
	lock xaddl	%edx, (%rax)
	movl	%edx, %eax
	nop
.L31:
	cmpl	$1, %eax
	sete	%al
	testb	%al, %al
	je	.L25
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE24_M_release_last_use_coldEv
	nop
.L25:
	addq	$112, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag
	.section	.rdata$_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag,"dr"
	.linkonce same_size
	.align 8
_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag:
	.space 16
	.section	.text$_ZNSt19_Sp_make_shared_tag5_S_tiEv,"x"
	.linkonce discard
	.globl	_ZNSt19_Sp_make_shared_tag5_S_tiEv
	.def	_ZNSt19_Sp_make_shared_tag5_S_tiEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt19_Sp_make_shared_tag5_S_tiEv
_ZNSt19_Sp_make_shared_tag5_S_tiEv:
.LFB4576:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	leaq	_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag(%rip), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	.def	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE:
.LFB4856:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	$1, %edx
	movq	%rax, %rcx
	call	_ZN10QAtomicIntC1Ei
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, 8(%rax)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate15QSlotObjectBaseD2Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	.def	_ZN9QtPrivate15QSlotObjectBaseD2Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QSlotObjectBaseD2Ev
_ZN9QtPrivate15QSlotObjectBaseD2Ev:
.LFB4866:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN11QLatin1CharC1Ec,"x"
	.linkonce discard
	.align 2
	.globl	_ZN11QLatin1CharC1Ec
	.def	_ZN11QLatin1CharC1Ec;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN11QLatin1CharC1Ec
_ZN11QLatin1CharC1Ec:
.LFB4978:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, %eax
	movb	%al, 24(%rbp)
	movq	16(%rbp), %rax
	movzbl	24(%rbp), %edx
	movb	%dl, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK11QLatin1Char7unicodeEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK11QLatin1Char7unicodeEv
	.def	_ZNK11QLatin1Char7unicodeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK11QLatin1Char7unicodeEv
_ZNK11QLatin1Char7unicodeEv:
.LFB4980:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movzbl	(%rax), %eax
	movzbl	%al, %eax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK11QLatin1CharcvDsEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK11QLatin1CharcvDsEv
	.def	_ZNK11QLatin1CharcvDsEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK11QLatin1CharcvDsEv
_ZNK11QLatin1CharcvDsEv:
.LFB5015:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QLatin1Char7unicodeEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK10QArrayData22constAllocatedCapacityEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK10QArrayData22constAllocatedCapacityEv
	.def	_ZNK10QArrayData22constAllocatedCapacityEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK10QArrayData22constAllocatedCapacityEv
_ZNK10QArrayData22constAllocatedCapacityEv:
.LFB5159:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QArrayData3refEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QArrayData3refEv
	.def	_ZN10QArrayData3refEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QArrayData3refEv
_ZN10QArrayData3refEv:
.LFB5160:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN19QBasicAtomicIntegerIiE10refRelaxedEv
	movl	$1, %eax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QArrayData5derefEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QArrayData5derefEv
	.def	_ZN10QArrayData5derefEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QArrayData5derefEv
_ZN10QArrayData5derefEv:
.LFB5161:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN19QBasicAtomicIntegerIiE5derefEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QArrayData11needsDetachEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QArrayData11needsDetachEv
	.def	_ZN10QArrayData11needsDetachEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QArrayData11needsDetachEv
_ZN10QArrayData11needsDetachEv:
.LFB5163:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK19QBasicAtomicIntegerIiE11loadRelaxedEv
	cmpl	$1, %eax
	setg	%al
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK10QArrayData14detachCapacityEx,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK10QArrayData14detachCapacityEx
	.def	_ZNK10QArrayData14detachCapacityEx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK10QArrayData14detachCapacityEx
_ZNK10QArrayData14detachCapacityEx:
.LFB5164:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	addq	$4, %rax
	movl	$1, %edx
	movq	%rax, %rcx
	call	_ZNK6QFlagsIN10QArrayData11ArrayOptionEEanES1_
	movl	%eax, -4(%rbp)
	leaq	-4(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK6QFlagsIN10QArrayData11ArrayOptionEEcvjEv
	testl	%eax, %eax
	je	.L51
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK10QArrayData22constAllocatedCapacityEv
	cmpq	%rax, 24(%rbp)
	jge	.L51
	movl	$1, %eax
	jmp	.L52
.L51:
	movl	$0, %eax
.L52:
	testb	%al, %al
	je	.L53
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK10QArrayData22constAllocatedCapacityEv
	jmp	.L54
.L53:
	movq	24(%rbp), %rax
.L54:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
	.align 8
_ZN9QtPrivateL21MaxPrimitiveAlignmentE:
	.quad	16
	.section	.text$_ZNSt11char_traitsIcE4findEPKcyRS1_,"x"
	.linkonce discard
	.globl	_ZNSt11char_traitsIcE4findEPKcyRS1_
	.def	_ZNSt11char_traitsIcE4findEPKcyRS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt11char_traitsIcE4findEPKcyRS1_
_ZNSt11char_traitsIcE4findEPKcyRS1_:
.LFB5244:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	cmpq	$0, 24(%rbp)
	jne	.L56
	movl	$0, %eax
	jmp	.L57
.L56:
	call	_ZSt23__is_constant_evaluatedv
	testb	%al, %al
	je	.L58
	movq	32(%rbp), %rcx
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN9__gnu_cxx11char_traitsIcE4findEPKcyRS2_
	jmp	.L57
.L58:
	movq	32(%rbp), %rax
	movzbl	(%rax), %eax
	movsbl	%al, %edx
	movq	24(%rbp), %rcx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	memchr
	nop
.L57:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z8qstrnlenPKcy,"x"
	.linkonce discard
	.globl	_Z8qstrnlenPKcy
	.def	_Z8qstrnlenPKcy;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z8qstrnlenPKcy
_Z8qstrnlenPKcy:
.LFB6068:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	cmpq	$0, 16(%rbp)
	jne	.L60
	movl	$0, %eax
	jmp	.L61
.L60:
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	memchr
	movq	%rax, -8(%rbp)
	cmpq	$0, -8(%rbp)
	je	.L62
	movq	-8(%rbp), %rax
	subq	16(%rbp), %rax
	jmp	.L64
.L62:
	movq	24(%rbp), %rax
.L64:
	nop
.L61:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QByteArrayView21lengthHelperCharArrayEPKcy,"x"
	.linkonce discard
	.globl	_ZN14QByteArrayView21lengthHelperCharArrayEPKcy
	.def	_ZN14QByteArrayView21lengthHelperCharArrayEPKcy;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QByteArrayView21lengthHelperCharArrayEPKcy
_ZN14QByteArrayView21lengthHelperCharArrayEPKcy:
.LFB6072:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$152, %rsp
	.seh_stackalloc	152
	leaq	144(%rsp), %rbp
	.seh_setframe	%rbp, 144
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movb	$0, -73(%rbp)
	leaq	-73(%rbp), %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNSt11char_traitsIcE4findEPKcyRS1_
	movq	%rax, -8(%rbp)
	cmpq	$0, -8(%rbp)
	jne	.L66
	movq	40(%rbp), %rax
	movq	32(%rbp), %rdx
	movq	%rdx, -104(%rbp)
	movq	%rax, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -32(%rbp)
	movq	-32(%rbp), %rax
	movq	%rax, -40(%rbp)
	leaq	-104(%rbp), %rax
	movq	%rax, -48(%rbp)
	nop
	movq	-40(%rbp), %rdx
	leaq	-104(%rbp), %rax
	movl	%ebx, %r8d
	movq	%rax, %rcx
	call	_ZSt9__advanceIPKcxEvRT_T0_St26random_access_iterator_tag
	nop
	movq	-104(%rbp), %rax
	jmp	.L69
.L66:
	movq	-8(%rbp), %rax
.L69:
	movq	%rax, -16(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, -88(%rbp)
	movq	-16(%rbp), %rax
	movq	%rax, -56(%rbp)
	nop
	movq	-88(%rbp), %rax
	movq	%rax, -64(%rbp)
	movq	-56(%rbp), %rax
	movq	%rax, -72(%rbp)
	movq	-72(%rbp), %rax
	subq	-64(%rbp), %rax
	nop
	addq	$152, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QByteArrayView10castHelperEPKc,"x"
	.linkonce discard
	.globl	_ZN14QByteArrayView10castHelperEPKc
	.def	_ZN14QByteArrayView10castHelperEPKc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QByteArrayView10castHelperEPKc
_ZN14QByteArrayView10castHelperEPKc:
.LFB6074:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK14QByteArrayView4sizeEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK14QByteArrayView4sizeEv
	.def	_ZNK14QByteArrayView4sizeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK14QByteArrayView4sizeEv
_ZNK14QByteArrayView4sizeEv:
.LFB6089:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK14QByteArrayView4dataEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK14QByteArrayView4dataEv
	.def	_ZNK14QByteArrayView4dataEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK14QByteArrayView4dataEv
_ZNK14QByteArrayView4dataEv:
.LFB6090:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK14QByteArrayView7indexOfEcx,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK14QByteArrayView7indexOfEcx
	.def	_ZNK14QByteArrayView7indexOfEcx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK14QByteArrayView7indexOfEcx
_ZNK14QByteArrayView7indexOfEcx:
.LFB6122:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, %eax
	movq	%r8, 32(%rbp)
	movb	%al, 24(%rbp)
	movsbl	24(%rbp), %ecx
	movq	16(%rbp), %rax
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	movq	32(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movl	%ecx, %r8d
	movq	%rax, %rcx
	call	_ZN9QtPrivate13findByteArrayE14QByteArrayViewxc
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate13findByteArrayE14QByteArrayViewxc,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate13findByteArrayE14QByteArrayViewxc
	.def	_ZN9QtPrivate13findByteArrayE14QByteArrayViewxc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate13findByteArrayE14QByteArrayViewxc
_ZN9QtPrivate13findByteArrayE14QByteArrayViewxc:
.LFB6205:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, %rbx
	movq	(%rbx), %rcx
	movq	8(%rbx), %rbx
	movq	%rcx, -32(%rbp)
	movq	%rbx, -24(%rbp)
	movq	%rdx, 40(%rbp)
	movl	%r8d, %eax
	movb	%al, 48(%rbp)
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK14QByteArrayView4sizeEv
	negq	%rax
	cmpq	%rax, 40(%rbp)
	setl	%al
	testb	%al, %al
	je	.L83
	movq	$-1, %rax
	jmp	.L84
.L83:
	cmpq	$0, 40(%rbp)
	jns	.L85
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK14QByteArrayView4sizeEv
	addq	%rax, 40(%rbp)
.L85:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK14QByteArrayView4sizeEv
	cmpq	%rax, 40(%rbp)
	setl	%al
	testb	%al, %al
	je	.L86
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK14QByteArrayView4dataEv
	movq	%rax, -8(%rbp)
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK14QByteArrayView4sizeEv
	subq	40(%rbp), %rax
	movq	%rax, %r8
	movsbl	48(%rbp), %eax
	movq	40(%rbp), %rcx
	movq	-8(%rbp), %rdx
	addq	%rdx, %rcx
	movl	%eax, %edx
	call	memchr
	movq	%rax, -16(%rbp)
	cmpq	$0, -16(%rbp)
	je	.L86
	movq	-16(%rbp), %rax
	subq	-8(%rbp), %rax
	jmp	.L84
.L86:
	movq	$-1, %rax
.L84:
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKR10QByteArray4leftEx,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKR10QByteArray4leftEx
	.def	_ZNKR10QByteArray4leftEx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKR10QByteArray4leftEx
_ZNKR10QByteArray4leftEx:
.LFB6222:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK10QByteArray4sizeEv
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	cmpq	%rax, %rdx
	setle	%al
	testb	%al, %al
	je	.L88
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayC1ERKS_
	jmp	.L89
.L88:
	movl	$0, -4(%rbp)
	leaq	-4(%rbp), %rdx
	leaq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_Z4qMaxIxiEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_
	movq	%rax, %rcx
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNKR10QByteArray5firstEx
.L89:
	movq	16(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QByteArrayC1EOS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QByteArrayC1EOS_
	.def	_ZN10QByteArrayC1EOS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QByteArrayC1EOS_
_ZN10QByteArrayC1EOS_:
.LFB6226:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIcEC1EOS0_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKR10QByteArray5firstEx,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKR10QByteArray5firstEx
	.def	_ZNKR10QByteArray5firstEx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKR10QByteArray5firstEx
_ZNKR10QByteArray5firstEx:
.LFB6229:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	$0, -16(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, -24(%rbp)
	nop
	movq	16(%rbp), %rax
	movq	32(%rbp), %rcx
	movq	24(%rbp), %rdx
	movq	%rcx, %r9
	movl	$0, %r8d
	movq	%rax, %rcx
	call	_ZNKR10QByteArray6slicedExx
	movq	16(%rbp), %rax
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKR10QByteArray6slicedExx,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKR10QByteArray6slicedExx
	.def	_ZNKR10QByteArray6slicedExx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKR10QByteArray6slicedExx
_ZNKR10QByteArray6slicedExx:
.LFB6232:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, -16(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, -24(%rbp)
	nop
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerIcE4dataEv
	movq	32(%rbp), %rdx
	addq	%rax, %rdx
	movq	40(%rbp), %rcx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	movq	__imp__ZN10QByteArrayC1EPKcx(%rip), %rax
	call	*%rax
	movq	16(%rbp), %rax
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNO10QByteArray7trimmedEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNO10QByteArray7trimmedEv
	.def	_ZNO10QByteArray7trimmedEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNO10QByteArray7trimmedEv
_ZNO10QByteArray7trimmedEv:
.LFB6251:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN10QByteArray14trimmed_helperERS_(%rip), %rax
	call	*%rax
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QByteArraypLEc,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QByteArraypLEc
	.def	_ZN10QByteArraypLEc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QByteArraypLEc
_ZN10QByteArraypLEc:
.LFB6275:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, %eax
	movb	%al, 24(%rbp)
	movsbl	24(%rbp), %edx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN10QByteArray6appendEc(%rip), %rax
	call	*%rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QByteArraypLERKS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QByteArraypLERKS_
	.def	_ZN10QByteArraypLERKS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QByteArraypLERKS_
_ZN10QByteArraypLERKS_:
.LFB6277:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN10QByteArray6appendERKS_(%rip), %rax
	call	*%rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK10QByteArray5beginEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK10QByteArray5beginEv
	.def	_ZNK10QByteArray5beginEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK10QByteArray5beginEv
_ZNK10QByteArray5beginEv:
.LFB6283:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerIcE4dataEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZNK10QByteArray4sizeEvENKUlvE_clEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZZNK10QByteArray4sizeEvENKUlvE_clEv
	.def	_ZZNK10QByteArray4sizeEvENKUlvE_clEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZNK10QByteArray4sizeEvENKUlvE_clEv
_ZZNK10QByteArray4sizeEvENKUlvE_clEv:
.LFB6310:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK10QByteArray4sizeEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK10QByteArray4sizeEv
	.def	_ZNK10QByteArray4sizeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK10QByteArray4sizeEv
_ZNK10QByteArray4sizeEv:
.LFB6309:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movabsq	$9223372036854775789, %rax
	movq	%rax, -8(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZNK10QByteArray4sizeEvENKUlvE_clEv
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QByteArrayC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QByteArrayC1Ev
	.def	_ZN10QByteArrayC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QByteArrayC1Ev
_ZN10QByteArrayC1Ev:
.LFB6422:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIcEC1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QByteArrayD1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QByteArrayD1Ev
	.def	_ZN10QByteArrayD1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QByteArrayD1Ev
_ZN10QByteArrayD1Ev:
.LFB6425:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIcED1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QByteArrayC1ERKS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QByteArrayC1ERKS_
	.def	_ZN10QByteArrayC1ERKS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QByteArrayC1ERKS_
_ZN10QByteArrayC1ERKS_:
.LFB6436:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIcEC1ERKS0_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK10QByteArray8containsEc,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK10QByteArray8containsEc
	.def	_ZNK10QByteArray8containsEc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK10QByteArray8containsEc
_ZNK10QByteArray8containsEc:
.LFB6445:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, %eax
	movb	%al, 24(%rbp)
	movsbl	24(%rbp), %edx
	movq	16(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	call	_ZNK10QByteArray7indexOfEcx
	cmpq	$-1, %rax
	setne	%al
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZplO10QByteArrayc,"x"
	.linkonce discard
	.globl	_ZplO10QByteArrayc
	.def	_ZplO10QByteArrayc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZplO10QByteArrayc
_ZplO10QByteArrayc:
.LFB6453:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movl	%r8d, %eax
	movb	%al, 32(%rbp)
	movsbl	32(%rbp), %edx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArraypLEc
	movq	%rax, %rcx
	call	_ZSt4moveIR10QByteArrayEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayC1EOS_
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK10QByteArray7indexOfEcx,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK10QByteArray7indexOfEcx
	.def	_ZNK10QByteArray7indexOfEcx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK10QByteArray7indexOfEcx
_ZNK10QByteArray7indexOfEcx:
.LFB6466:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, %eax
	movq	%r8, 32(%rbp)
	movb	%al, 24(%rbp)
	leaq	-16(%rbp), %rax
	movq	16(%rbp), %rdx
	movq	%rax, %rcx
	call	_Z28qToByteArrayViewIgnoringNullI10QByteArrayLb1EE14QByteArrayViewRKT_
	movsbl	24(%rbp), %edx
	movq	32(%rbp), %rcx
	leaq	-16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNK14QByteArrayView7indexOfEcx
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate15qstrnlen_helperEPKcy,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate15qstrnlen_helperEPKcy
	.def	_ZN9QtPrivate15qstrnlen_helperEPKcy;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15qstrnlen_helperEPKcy
_ZN9QtPrivate15qstrnlen_helperEPKcy:
.LFB6490:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_Z8qstrnlenPKcy
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK11QStringView4sizeEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK11QStringView4sizeEv
	.def	_ZNK11QStringView4sizeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK11QStringView4sizeEv
_ZNK11QStringView4sizeEv:
.LFB6510:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK11QStringView4dataEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK11QStringView4dataEv
	.def	_ZNK11QStringView4dataEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK11QStringView4dataEv
_ZNK11QStringView4dataEv:
.LFB6511:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z13comparesEqualRK11QStringViewS1_,"x"
	.linkonce discard
	.globl	_Z13comparesEqualRK11QStringViewS1_
	.def	_Z13comparesEqualRK11QStringViewS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z13comparesEqualRK11QStringViewS1_
_Z13comparesEqualRK11QStringViewS1_:
.LFB6560:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QStringView4sizeEv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QStringView4sizeEv
	cmpq	%rax, %rbx
	jne	.L122
	movq	32(%rbp), %rax
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	movq	40(%rbp), %rax
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	leaq	-32(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QtPrivate12equalStringsE11QStringViewS0_(%rip), %rax
	call	*%rax
	testb	%al, %al
	je	.L122
	movl	$1, %eax
	jmp	.L123
.L122:
	movl	$0, %eax
.L123:
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QAnyStringViewC1E11QStringView,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QAnyStringViewC1E11QStringView
	.def	_ZN14QAnyStringViewC1E11QStringView;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QAnyStringViewC1E11QStringView
_ZN14QAnyStringViewC1E11QStringView:
.LFB7099:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate21lengthHelperContainerI11QStringViewEExRKT_
	movq	%rax, %rbx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QStringView4dataEv
	movq	%rax, %rdx
	nop
	movq	32(%rbp), %rax
	movq	%rbx, %r8
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1I5QCharLb1EEEPKT_x
	nop
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZNK7QString4sizeEvENKUlvE_clEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZZNK7QString4sizeEvENKUlvE_clEv
	.def	_ZZNK7QString4sizeEvENKUlvE_clEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZNK7QString4sizeEvENKUlvE_clEv
_ZZNK7QString4sizeEvENKUlvE_clEv:
.LFB7224:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString4sizeEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString4sizeEv
	.def	_ZNK7QString4sizeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString4sizeEv
_ZNK7QString4sizeEv:
.LFB7223:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movabsq	$4611686018427387894, %rax
	movq	%rax, -8(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZNK7QString4sizeEvENKUlvE_clEv
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString7isEmptyEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString7isEmptyEv
	.def	_ZNK7QString7isEmptyEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString7isEmptyEv
_ZNK7QString7isEmptyEv:
.LFB7227:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString4sizeEv
	testq	%rax, %rax
	sete	%al
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QStringC1EOS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QStringC1EOS_
	.def	_ZN7QStringC1EOS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QStringC1EOS_
_ZN7QStringC1EOS_:
.LFB7248:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EOS0_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKR7QString7trimmedEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKR7QString7trimmedEv
	.def	_ZNKR7QString7trimmedEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKR7QString7trimmedEv
_ZNKR7QString7trimmedEv:
.LFB7269:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN7QString14trimmed_helperERKS_(%rip), %rax
	call	*%rax
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QStringpLERKS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QStringpLERKS_
	.def	_ZN7QStringpLERKS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QStringpLERKS_
_ZN7QStringpLERKS_:
.LFB7287:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN7QString6appendERKS_(%rip), %rax
	call	*%rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKR7QString6toUtf8Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKR7QString6toUtf8Ev
	.def	_ZNKR7QString6toUtf8Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKR7QString6toUtf8Ev
_ZNKR7QString6toUtf8Ev:
.LFB7301:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN7QString13toUtf8_helperERKS_(%rip), %rax
	call	*%rax
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z13comparesEqualRK7QStringS1_,"x"
	.linkonce discard
	.globl	_Z13comparesEqualRK7QStringS1_
	.def	_Z13comparesEqualRK7QStringS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z13comparesEqualRK7QStringS1_
_Z13comparesEqualRK7QStringS1_:
.LFB7330:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN11QStringViewC1I7QStringLb1EEERKT_
	movq	16(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN11QStringViewC1I7QStringLb1EEERKT_
	leaq	-32(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_Z13comparesEqualRK11QStringViewS1_
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZeqRK7QStringS1_,"x"
	.linkonce discard
	.globl	_ZeqRK7QStringS1_
	.def	_ZeqRK7QStringS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZeqRK7QStringS1_
_ZeqRK7QStringS1_:
.LFB7332:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_Z13comparesEqualRK7QStringS1_
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QStringC1EPKc,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QStringC1EPKc
	.def	_ZN7QStringC1EPKc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QStringC1EPKc
_ZN7QStringC1EPKc:
.LFB7442:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	leaq	24(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1IPKcLb1EEERKT_
	movq	16(%rbp), %rcx
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	leaq	-32(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZN7QString8fromUtf8E14QByteArrayView(%rip), %rax
	call	*%rax
	nop
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QStringC1EO17QArrayDataPointerIDsE,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QStringC1EO17QArrayDataPointerIDsE
	.def	_ZN7QStringC1EO17QArrayDataPointerIDsE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QStringC1EO17QArrayDataPointerIDsE
_ZN7QStringC1EO17QArrayDataPointerIDsE:
.LFB7535:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EOS0_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QAnyStringViewC1ERK7QString,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QAnyStringViewC1ERK7QString
	.def	_ZN14QAnyStringViewC1ERK7QString;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QAnyStringViewC1ERK7QString
_ZN14QAnyStringViewC1ERK7QString:
.LFB7567:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString5beginEv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString4sizeEv
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rbx, %rdx
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1I5QCharLb1EEEPKT_x
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString4dataEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString4dataEv
	.def	_ZNK7QString4dataEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString4dataEv
_ZNK7QString4dataEv:
.LFB7575:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerIDsE4dataEv
	testq	%rax, %rax
	je	.L147
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerIDsE4dataEv
	jmp	.L149
.L147:
	movq	__imp__ZN7QString6_emptyE(%rip), %rax
.L149:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString9constDataEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString9constDataEv
	.def	_ZNK7QString9constDataEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString9constDataEv
_ZNK7QString9constDataEv:
.LFB7577:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString4dataEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QStringC1ERKS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QStringC1ERKS_
	.def	_ZN7QStringC1ERKS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QStringC1ERKS_
_ZN7QStringC1ERKS_:
.LFB7583:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1ERKS0_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString12toWCharArrayEPw,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString12toWCharArrayEPw
	.def	_ZNK7QString12toWCharArrayEPw;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString12toWCharArrayEPw
_ZNK7QString12toWCharArrayEPw:
.LFB7593:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	leaq	-16(%rbp), %rax
	movq	16(%rbp), %rdx
	movq	%rax, %rcx
	call	_Z25qToStringViewIgnoringNullI7QStringLb1EE11QStringViewRKT_
	movq	24(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QStringView12toWCharArrayEPw
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK11QStringView12toWCharArrayEPw,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK11QStringView12toWCharArrayEPw
	.def	_ZNK11QStringView12toWCharArrayEPw;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK11QStringView12toWCharArrayEPw
_ZNK11QStringView12toWCharArrayEPw:
.LFB7594:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QStringView4dataEv
	movq	%rax, -8(%rbp)
	cmpq	$0, -8(%rbp)
	je	.L156
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QStringView4sizeEv
	leaq	(%rax,%rax), %rcx
	movq	-8(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	memcpy
.L156:
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QStringView4sizeEv
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QStringC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QStringC1Ev
	.def	_ZN7QStringC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QStringC1Ev
_ZN7QStringC1Ev:
.LFB7598:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QStringD1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QStringD1Ev
	.def	_ZN7QStringD1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QStringD1Ev
_ZN7QStringD1Ev:
.LFB7601:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString5beginEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString5beginEv
	.def	_ZNK7QString5beginEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString5beginEv
_ZNK7QString5beginEv:
.LFB7608:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerIDsE4dataEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZplRK7QStringS1_,"x"
	.linkonce discard
	.globl	_ZplRK7QStringS1_
	.def	_ZplRK7QStringS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZplRK7QStringS1_
_ZplRK7QStringS1_:
.LFB7619:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	48(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
.LEHB0:
	call	_ZN7QStringpLERKS_
.LEHE0:
	jmp	.L166
.L165:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB1:
	call	_Unwind_Resume
.LEHE1:
.L166:
	movq	32(%rbp), %rax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA7619:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE7619-.LLSDACSB7619
.LLSDACSB7619:
	.uleb128 .LEHB0-.LFB7619
	.uleb128 .LEHE0-.LEHB0
	.uleb128 .L165-.LFB7619
	.uleb128 0
	.uleb128 .LEHB1-.LFB7619
	.uleb128 .LEHE1-.LEHB1
	.uleb128 0
	.uleb128 0
.LLSDACSE7619:
	.section	.text$_ZplRK7QStringS1_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZplO7QStringRKS_,"x"
	.linkonce discard
	.globl	_ZplO7QStringRKS_
	.def	_ZplO7QStringRKS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZplO7QStringRKS_
_ZplO7QStringRKS_:
.LFB7620:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringpLERKS_
	movq	%rax, %rcx
	call	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EOS_
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString12toStdWStringB5cxx11Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString12toStdWStringB5cxx11Ev
	.def	_ZNK7QString12toStdWStringB5cxx11Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString12toStdWStringB5cxx11Ev
_ZNK7QString12toStdWStringB5cxx11Ev:
.LFB7633:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEEC1Ev
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString4sizeEv
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
.LEHB2:
	call	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEE6resizeEy
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEE4dataEv
	movq	%rax, %rdx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString12toWCharArrayEPw
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEE6resizeEy
.LEHE2:
	jmp	.L173
.L172:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB3:
	call	_Unwind_Resume
.LEHE3:
.L173:
	movq	32(%rbp), %rax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA7633:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE7633-.LLSDACSB7633
.LLSDACSB7633:
	.uleb128 .LEHB2-.LFB7633
	.uleb128 .LEHE2-.LEHB2
	.uleb128 .L172-.LFB7633
	.uleb128 0
	.uleb128 .LEHB3-.LFB7633
	.uleb128 .LEHE3-.LEHB3
	.uleb128 0
	.uleb128 0
.LLSDACSE7633:
	.section	.text$_ZNK7QString12toStdWStringB5cxx11Ev,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZN9QtPrivate13QAnyStringArgC1E14QAnyStringView,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate13QAnyStringArgC1E14QAnyStringView
	.def	_ZN9QtPrivate13QAnyStringArgC1E14QAnyStringView;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate13QAnyStringArgC1E14QAnyStringView
_ZN9QtPrivate13QAnyStringArgC1E14QAnyStringView:
.LFB7669:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$24, %rsp
	.seh_stackalloc	24
	leaq	16(%rsp), %rbp
	.seh_setframe	%rbp, 16
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	movq	32(%rbp), %rax
	movb	$1, (%rax)
	movq	32(%rbp), %rcx
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, 8(%rcx)
	movq	%rdx, 16(%rcx)
	nop
	addq	$24, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16qStringLikeToArgE14QAnyStringView,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate16qStringLikeToArgE14QAnyStringView
	.def	_ZN9QtPrivate16qStringLikeToArgE14QAnyStringView;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16qStringLikeToArgE14QAnyStringView
_ZN9QtPrivate16qStringLikeToArgE14QAnyStringView:
.LFB7671:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	leaq	-32(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate13QAnyStringArgC1E14QAnyStringView
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringED1Ev
	.def	_ZN5QListI7QStringED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringED1Ev
_ZN5QListI7QStringED1Ev:
.LFB8218:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringED1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16QMetaAssociation17canGetMappedAtKeyEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16QMetaAssociation17canGetMappedAtKeyEv
	.def	_ZNK16QMetaAssociation17canGetMappedAtKeyEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16QMetaAssociation17canGetMappedAtKeyEv
_ZNK16QMetaAssociation17canGetMappedAtKeyEv:
.LFB9049:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation1dEv
	movq	%rax, -8(%rbp)
	cmpq	$0, -8(%rbp)
	je	.L179
	movq	-8(%rbp), %rax
	movq	160(%rax), %rax
	testq	%rax, %rax
	setne	%al
	jmp	.L180
.L179:
	movl	$0, %eax
.L180:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16QMetaAssociation11mappedAtKeyEPKvS1_Pv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16QMetaAssociation11mappedAtKeyEPKvS1_Pv
	.def	_ZNK16QMetaAssociation11mappedAtKeyEPKvS1_Pv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16QMetaAssociation11mappedAtKeyEPKvS1_Pv
_ZNK16QMetaAssociation11mappedAtKeyEPKvS1_Pv:
.LFB9050:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation17canGetMappedAtKeyEv
	testb	%al, %al
	je	.L183
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation1dEv
	movq	160(%rax), %r9
	movq	40(%rbp), %rcx
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	*%r9
.L183:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16QMetaAssociation19canGetKeyAtIteratorEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16QMetaAssociation19canGetKeyAtIteratorEv
	.def	_ZNK16QMetaAssociation19canGetKeyAtIteratorEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16QMetaAssociation19canGetKeyAtIteratorEv
_ZNK16QMetaAssociation19canGetKeyAtIteratorEv:
.LFB9053:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation1dEv
	movq	%rax, -8(%rbp)
	cmpq	$0, -8(%rbp)
	je	.L185
	movq	-8(%rbp), %rax
	movq	192(%rax), %rax
	testq	%rax, %rax
	setne	%al
	jmp	.L186
.L185:
	movl	$0, %eax
.L186:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16QMetaAssociation13keyAtIteratorEPKvPv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16QMetaAssociation13keyAtIteratorEPKvPv
	.def	_ZNK16QMetaAssociation13keyAtIteratorEPKvPv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16QMetaAssociation13keyAtIteratorEPKvPv
_ZNK16QMetaAssociation13keyAtIteratorEPKvPv:
.LFB9054:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation19canGetKeyAtIteratorEv
	testb	%al, %al
	je	.L189
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation1dEv
	movq	192(%rax), %r8
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	*%r8
.L189:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16QMetaAssociation24canGetKeyAtConstIteratorEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16QMetaAssociation24canGetKeyAtConstIteratorEv
	.def	_ZNK16QMetaAssociation24canGetKeyAtConstIteratorEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16QMetaAssociation24canGetKeyAtConstIteratorEv
_ZNK16QMetaAssociation24canGetKeyAtConstIteratorEv:
.LFB9055:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation1dEv
	movq	%rax, -8(%rbp)
	cmpq	$0, -8(%rbp)
	je	.L191
	movq	-8(%rbp), %rax
	movq	200(%rax), %rax
	testq	%rax, %rax
	setne	%al
	jmp	.L192
.L191:
	movl	$0, %eax
.L192:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16QMetaAssociation18keyAtConstIteratorEPKvPv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16QMetaAssociation18keyAtConstIteratorEPKvPv
	.def	_ZNK16QMetaAssociation18keyAtConstIteratorEPKvPv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16QMetaAssociation18keyAtConstIteratorEPKvPv
_ZNK16QMetaAssociation18keyAtConstIteratorEPKvPv:
.LFB9056:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation24canGetKeyAtConstIteratorEv
	testb	%al, %al
	je	.L195
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation1dEv
	movq	200(%rax), %r8
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	*%r8
.L195:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16QMetaAssociation27canGetMappedAtConstIteratorEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16QMetaAssociation27canGetMappedAtConstIteratorEv
	.def	_ZNK16QMetaAssociation27canGetMappedAtConstIteratorEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16QMetaAssociation27canGetMappedAtConstIteratorEv
_ZNK16QMetaAssociation27canGetMappedAtConstIteratorEv:
.LFB9059:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation1dEv
	movq	%rax, -8(%rbp)
	cmpq	$0, -8(%rbp)
	je	.L197
	movq	-8(%rbp), %rax
	movq	216(%rax), %rax
	testq	%rax, %rax
	setne	%al
	jmp	.L198
.L197:
	movl	$0, %eax
.L198:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16QMetaAssociation21mappedAtConstIteratorEPKvPv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16QMetaAssociation21mappedAtConstIteratorEPKvPv
	.def	_ZNK16QMetaAssociation21mappedAtConstIteratorEPKvPv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16QMetaAssociation21mappedAtConstIteratorEPKvPv
_ZNK16QMetaAssociation21mappedAtConstIteratorEPKvPv:
.LFB9060:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation27canGetMappedAtConstIteratorEv
	testb	%al, %al
	je	.L201
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK16QMetaAssociation1dEv
	movq	216(%rax), %r8
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	*%r8
.L201:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16QMetaAssociation1dEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16QMetaAssociation1dEv
	.def	_ZNK16QMetaAssociation1dEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16QMetaAssociation1dEv
_ZNK16QMetaAssociation1dEv:
.LFB9074:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QMetaTypeC1EPKN9QtPrivate18QMetaTypeInterfaceE,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QMetaTypeC1EPKN9QtPrivate18QMetaTypeInterfaceE
	.def	_ZN9QMetaTypeC1EPKN9QtPrivate18QMetaTypeInterfaceE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QMetaTypeC1EPKN9QtPrivate18QMetaTypeInterfaceE
_ZN9QMetaTypeC1EPKN9QtPrivate18QMetaTypeInterfaceE:
.LFB9628:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK9QMetaType2idEi,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK9QMetaType2idEi
	.def	_ZNK9QMetaType2idEi;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK9QMetaType2idEi
_ZNK9QMetaType2idEi:
.LFB9630:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK9QMetaType14registerHelperEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z13comparesEqualRK9QMetaTypeS1_,"x"
	.linkonce discard
	.globl	_Z13comparesEqualRK9QMetaTypeS1_
	.def	_Z13comparesEqualRK9QMetaTypeS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z13comparesEqualRK9QMetaTypeS1_
_Z13comparesEqualRK9QMetaTypeS1_:
.LFB9637:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rdx
	movq	24(%rbp), %rax
	movq	(%rax), %rax
	cmpq	%rax, %rdx
	jne	.L208
	movl	$1, %eax
	jmp	.L209
.L208:
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L210
	movq	24(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	jne	.L211
.L210:
	movl	$0, %eax
	jmp	.L209
.L211:
	movq	16(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZNK9QMetaType2idEi
	movl	%eax, -4(%rbp)
	movq	24(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZNK9QMetaType2idEi
	movl	%eax, -8(%rbp)
	movl	-4(%rbp), %eax
	cmpl	-8(%rbp), %eax
	sete	%al
.L209:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZeqRK9QMetaTypeS1_,"x"
	.linkonce discard
	.globl	_ZeqRK9QMetaTypeS1_
	.def	_ZeqRK9QMetaTypeS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZeqRK9QMetaTypeS1_
_ZeqRK9QMetaTypeS1_:
.LFB9638:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_Z13comparesEqualRK9QMetaTypeS1_
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK9QMetaType14registerHelperEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK9QMetaType14registerHelperEv
	.def	_ZNK9QMetaType14registerHelperEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK9QMetaType14registerHelperEv
_ZNK9QMetaType14registerHelperEv:
.LFB9668:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L215
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	addq	$12, %rax
	movq	%rax, %rcx
	call	_ZNK19QBasicAtomicIntegerIiE11loadRelaxedEv
	movl	%eax, -4(%rbp)
	cmpl	$0, -4(%rbp)
	setne	%al
	movzbl	%al, %eax
	testl	%eax, %eax
	je	.L216
	movl	-4(%rbp), %eax
	jmp	.L217
.L216:
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QMetaType14registerHelperEPKN9QtPrivate18QMetaTypeInterfaceE(%rip), %rax
	call	*%rax
	jmp	.L217
.L215:
	movl	$0, %eax
.L217:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN12QMetaTypeId2I8QVariantE11nameAsArrayE
	.section	.rdata$_ZN12QMetaTypeId2I8QVariantE11nameAsArrayE,"dr"
	.linkonce same_size
	.align 8
_ZN12QMetaTypeId2I8QVariantE11nameAsArrayE:
	.ascii "QVariant\0"
	.section	.text$_ZN19QBasicAtomicIntegerIiEC2Ei,"x"
	.linkonce discard
	.align 2
	.globl	_ZN19QBasicAtomicIntegerIiEC2Ei
	.def	_ZN19QBasicAtomicIntegerIiEC2Ei;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN19QBasicAtomicIntegerIiEC2Ei
_ZN19QBasicAtomicIntegerIiEC2Ei:
.LFB9872:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movq	%rax, %rcx
	call	_ZNSt6atomicIiEC1Ei
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt13__atomic_baseIiEC2Ei,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt13__atomic_baseIiEC2Ei
	.def	_ZNSt13__atomic_baseIiEC2Ei;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt13__atomic_baseIiEC2Ei
_ZNSt13__atomic_baseIiEC2Ei:
.LFB9875:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9__gnu_cxx11char_traitsIcE2eqERKcS3_,"x"
	.linkonce discard
	.globl	_ZN9__gnu_cxx11char_traitsIcE2eqERKcS3_
	.def	_ZN9__gnu_cxx11char_traitsIcE2eqERKcS3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9__gnu_cxx11char_traitsIcE2eqERKcS3_
_ZN9__gnu_cxx11char_traitsIcE2eqERKcS3_:
.LFB9882:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movzbl	(%rax), %edx
	movq	24(%rbp), %rax
	movzbl	(%rax), %eax
	cmpb	%al, %dl
	sete	%al
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9__gnu_cxx11char_traitsIcE4findEPKcyRS2_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9__gnu_cxx11char_traitsIcE4findEPKcyRS2_
	.def	_ZN9__gnu_cxx11char_traitsIcE4findEPKcyRS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9__gnu_cxx11char_traitsIcE4findEPKcyRS2_
_ZN9__gnu_cxx11char_traitsIcE4findEPKcyRS2_:
.LFB9888:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	$0, -8(%rbp)
	jmp	.L223
.L226:
	movq	16(%rbp), %rdx
	movq	-8(%rbp), %rax
	leaq	(%rdx,%rax), %rcx
	movq	32(%rbp), %rax
	movq	%rax, %rdx
	call	_ZN9__gnu_cxx11char_traitsIcE2eqERKcS3_
	testb	%al, %al
	je	.L224
	movq	16(%rbp), %rdx
	movq	-8(%rbp), %rax
	addq	%rdx, %rax
	jmp	.L225
.L224:
	addq	$1, -8(%rbp)
.L223:
	movq	-8(%rbp), %rax
	cmpq	24(%rbp), %rax
	jb	.L226
	movl	$0, %eax
.L225:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate15ConnectionTypesINS_4ListIJEEELb1EE5typesEv,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate15ConnectionTypesINS_4ListIJEEELb1EE5typesEv
	.def	_ZN9QtPrivate15ConnectionTypesINS_4ListIJEEELb1EE5typesEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15ConnectionTypesINS_4ListIJEEELb1EE5typesEv
_ZN9QtPrivate15ConnectionTypesINS_4ListIJEEELb1EE5typesEv:
.LFB9990:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxvEERKT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxvEERKT_
	.def	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxvEERKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxvEERKT_
_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxvEERKT_:
.LFB10070:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000000000EEE5countEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000000000EEE5countEv
	.def	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000000000EEE5countEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000000000EEE5countEv
_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000000000EEE5countEv:
.LFB10072:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chrono8durationIxSt5ratioILx1ELx1EEEC1IxvEERKT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt6chrono8durationIxSt5ratioILx1ELx1EEEC1IxvEERKT_
	.def	_ZNSt6chrono8durationIxSt5ratioILx1ELx1EEEC1IxvEERKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chrono8durationIxSt5ratioILx1ELx1EEEC1IxvEERKT_
_ZNSt6chrono8durationIxSt5ratioILx1ELx1EEEC1IxvEERKT_:
.LFB10091:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QObject11setPropertyEPKcO8QVariant,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QObject11setPropertyEPKcO8QVariant
	.def	_ZN7QObject11setPropertyEPKcO8QVariant;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QObject11setPropertyEPKcO8QVariant
_ZN7QObject11setPropertyEPKcO8QVariant:
.LFB10121:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %r8
	movq	32(%rbp), %rcx
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%r8, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
	movq	__imp__ZN7QObject13doSetPropertyEPKcRK8QVariantPS2_(%rip), %rax
	call	*%rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QDebugC1ERKS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QDebugC1ERKS_
	.def	_ZN6QDebugC1ERKS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QDebugC1ERKS_
_ZN6QDebugC1ERKS_:
.LFB13038:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movl	40(%rax), %edx
	addl	$1, %edx
	movl	%edx, 40(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QDebugC1EOS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QDebugC1EOS_
	.def	_ZN6QDebugC1EOS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QDebugC1EOS_
_ZN6QDebugC1EOS_:
.LFB13043:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	$0, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-8(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZSt8exchangeIPN6QDebug6StreamEDnET_RS3_OT0_
	movq	16(%rbp), %rdx
	movq	%rax, (%rdx)
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QDebug7nospaceEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QDebug7nospaceEv
	.def	_ZN6QDebug7nospaceEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QDebug7nospaceEv
_ZN6QDebug7nospaceEv:
.LFB13047:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movb	$0, 48(%rax)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QDebug10maybeSpaceEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QDebug10maybeSpaceEv
	.def	_ZN6QDebug10maybeSpaceEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QDebug10maybeSpaceEv
_ZN6QDebug10maybeSpaceEv:
.LFB13048:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movzbl	48(%rax), %eax
	testb	%al, %al
	je	.L240
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movl	$32, %edx
	movq	%rax, %rcx
	movq	__imp__ZN11QTextStreamlsEc(%rip), %rax
	call	*%rax
.L240:
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QDebuglsEc,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QDebuglsEc
	.def	_ZN6QDebuglsEc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QDebuglsEc
_ZN6QDebuglsEc:
.LFB13061:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, %eax
	movb	%al, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	movsbl	24(%rbp), %eax
	movl	%eax, %edx
	movq	__imp__ZN11QTextStreamlsEc(%rip), %rax
	call	*%rax
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QDebug10maybeSpaceEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QDebuglsEPKc,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QDebuglsEPKc
	.def	_ZN6QDebuglsEPKc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QDebuglsEPKc
_ZN6QDebuglsEPKc:
.LFB13075:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$104, %rsp
	.seh_stackalloc	104
	leaq	96(%rsp), %rbp
	.seh_setframe	%rbp, 96
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rbx
	leaq	40(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1IPKcLb1EEERKT_
	leaq	-48(%rbp), %rcx
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -64(%rbp)
	movq	%rdx, -56(%rbp)
	leaq	-64(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZN7QString8fromUtf8E14QByteArrayView(%rip), %rax
.LEHB4:
	call	*%rax
.LEHE4:
	leaq	-48(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZN11QTextStreamlsERK7QString(%rip), %rax
.LEHB5:
	call	*%rax
.LEHE5:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	32(%rbp), %rax
	movq	%rax, %rcx
.LEHB6:
	call	_ZN6QDebug10maybeSpaceEv
	jmp	.L248
.L247:
	movq	%rax, %rbx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.LEHE6:
.L248:
	addq	$104, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA13075:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE13075-.LLSDACSB13075
.LLSDACSB13075:
	.uleb128 .LEHB4-.LFB13075
	.uleb128 .LEHE4-.LEHB4
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB5-.LFB13075
	.uleb128 .LEHE5-.LEHB5
	.uleb128 .L247-.LFB13075
	.uleb128 0
	.uleb128 .LEHB6-.LFB13075
	.uleb128 .LEHE6-.LEHB6
	.uleb128 0
	.uleb128 0
.LLSDACSE13075:
	.section	.text$_ZN6QDebuglsEPKc,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZN6QDebuglsERK7QString,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QDebuglsERK7QString
	.def	_ZN6QDebuglsERK7QString;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QDebuglsERK7QString
_ZN6QDebuglsERK7QString:
.LFB13077:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString4sizeEv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString9constDataEv
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rbx, %r8
	movq	%rax, %rcx
	movq	__imp__ZN6QDebug9putStringEPK5QChary(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QDebug10maybeSpaceEv
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN8QVariant7PrivateUt_C1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN8QVariant7PrivateUt_C1Ev
	.def	_ZN8QVariant7PrivateUt_C1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN8QVariant7PrivateUt_C1Ev
_ZN8QVariant7PrivateUt_C1Ev:
.LFB13167:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	pxor	%xmm0, %xmm0
	movups	%xmm0, (%rax)
	movq	%xmm0, 16(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN8QVariant7PrivateC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN8QVariant7PrivateC1Ev
	.def	_ZN8QVariant7PrivateC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN8QVariant7PrivateC1Ev
_ZN8QVariant7PrivateC1Ev:
.LFB13169:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN8QVariant7PrivateUt_C1Ev
	movq	16(%rbp), %rax
	movzbl	24(%rax), %edx
	andl	$-2, %edx
	movb	%dl, 24(%rax)
	movq	16(%rbp), %rax
	movzbl	24(%rax), %edx
	orl	$2, %edx
	movb	%dl, 24(%rax)
	movq	16(%rbp), %rax
	movq	24(%rax), %rdx
	andl	$3, %edx
	movq	%rdx, 24(%rax)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN8QVariantC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN8QVariantC1Ev
	.def	_ZN8QVariantC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN8QVariantC1Ev
_ZN8QVariantC1Ev:
.LFB13177:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN8QVariant7PrivateC1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN8QVariantC1EOS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN8QVariantC1EOS_
	.def	_ZN8QVariantC1EOS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN8QVariantC1EOS_
_ZN8QVariantC1EOS_:
.LFB13203:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rcx
	movq	24(%rbp), %r8
	movq	(%r8), %rax
	movq	8(%r8), %rdx
	movq	%rax, (%rcx)
	movq	%rdx, 8(%rcx)
	movq	16(%r8), %rax
	movq	24(%r8), %rdx
	movq	%rax, 16(%rcx)
	movq	%rdx, 24(%rcx)
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN8QVariant7PrivateC1Ev
	movq	24(%rbp), %rcx
	movq	-32(%rbp), %rax
	movq	-24(%rbp), %rdx
	movq	%rax, (%rcx)
	movq	%rdx, 8(%rcx)
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, 16(%rcx)
	movq	%rdx, 24(%rcx)
	nop
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z13comparesEqualRK8QVariantS1_,"x"
	.linkonce discard
	.globl	_Z13comparesEqualRK8QVariantS1_
	.def	_Z13comparesEqualRK8QVariantS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z13comparesEqualRK8QVariantS1_
_Z13comparesEqualRK8QVariantS1_:
.LFB13240:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZNK8QVariant6equalsERKS_(%rip), %rax
	call	*%rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZeqRK8QVariantS1_,"x"
	.linkonce discard
	.globl	_ZeqRK8QVariantS1_
	.def	_ZeqRK8QVariantS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZeqRK8QVariantS1_
_ZeqRK8QVariantS1_:
.LFB13241:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_Z13comparesEqualRK8QVariantS1_
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringEC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringEC1Ev
	.def	_ZN5QListI7QStringEC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringEC1Ev
_ZN5QListI7QStringEC1Ev:
.LFB13896:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEC1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QTimer10toDurationEi,"x"
	.linkonce discard
	.globl	_ZN6QTimer10toDurationEi
	.def	_ZN6QTimer10toDurationEi;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10toDurationEi
_ZN6QTimer10toDurationEi:
.LFB14006:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	leaq	-8(%rbp), %rax
	leaq	16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000EEEC1IivEERKT_
	leaq	-8(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1000EEvEERKNS0_IT_T0_EE
	movq	-16(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA14006:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE14006-.LLSDACSB14006
.LLSDACSB14006:
.LLSDACSE14006:
	.section	.text$_ZN6QTimer10toDurationEi,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZN6QTimer14defaultTypeForEi,"x"
	.linkonce discard
	.globl	_ZN6QTimer14defaultTypeForEi
	.def	_ZN6QTimer14defaultTypeForEi;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QTimer14defaultTypeForEi
_ZN6QTimer14defaultTypeForEi:
.LFB14010:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	leaq	-8(%rbp), %rax
	leaq	16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000EEEC1IivEERKT_
	leaq	-8(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1000EEvEERKNS0_IT_T0_EE
	movq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QTimer14defaultTypeForENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEE
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA14010:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE14010-.LLSDACSB14010
.LLSDACSB14010:
.LLSDACSE14010:
	.section	.text$_ZN6QTimer14defaultTypeForEi,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZNSt8literals15chrono_literalsli1sIJLc50EEEENSt6chrono8durationIxSt5ratioILx1ELx1EEEEv,"x"
	.linkonce discard
	.globl	_ZNSt8literals15chrono_literalsli1sIJLc50EEEENSt6chrono8durationIxSt5ratioILx1ELx1EEEEv
	.def	_ZNSt8literals15chrono_literalsli1sIJLc50EEEENSt6chrono8durationIxSt5ratioILx1ELx1EEEEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt8literals15chrono_literalsli1sIJLc50EEEENSt6chrono8durationIxSt5ratioILx1ELx1EEEEv
_ZNSt8literals15chrono_literalsli1sIJLc50EEEENSt6chrono8durationIxSt5ratioILx1ELx1EEEEv:
.LFB14012:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	call	_ZNSt8literals15chrono_literals16__check_overflowINSt6chrono8durationIxSt5ratioILx1ELx1EEEEJLc50EEEET_v
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt8literals15chrono_literals16__check_overflowINSt6chrono8durationIxSt5ratioILx1ELx1EEEEJLc50EEEET_v,"x"
	.linkonce discard
	.globl	_ZNSt8literals15chrono_literals16__check_overflowINSt6chrono8durationIxSt5ratioILx1ELx1EEEEJLc50EEEET_v
	.def	_ZNSt8literals15chrono_literals16__check_overflowINSt6chrono8durationIxSt5ratioILx1ELx1EEEEJLc50EEEET_v;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt8literals15chrono_literals16__check_overflowINSt6chrono8durationIxSt5ratioILx1ELx1EEEEJLc50EEEET_v
_ZNSt8literals15chrono_literals16__check_overflowINSt6chrono8durationIxSt5ratioILx1ELx1EEEEJLc50EEEET_v:
.LFB14013:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	$2, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono8durationIxSt5ratioILx1ELx1EEEC1IxvEERKT_
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chronogeIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE,"x"
	.linkonce discard
	.globl	_ZNSt6chronogeIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE
	.def	_ZNSt6chronogeIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chronogeIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE
_ZNSt6chronogeIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE:
.LFB14014:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chronoltIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE
	xorl	$1, %eax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chronoltIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE,"x"
	.linkonce discard
	.globl	_ZNSt6chronoltIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE
	.def	_ZNSt6chronoltIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chronoltIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE
_ZNSt6chronoltIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE:
.LFB14015:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000000000EEE5countEv
	movq	%rax, %rbx
	movq	40(%rbp), %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1EEvEERKNS0_IT_T0_EE
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000000000EEE5countEv
	cmpq	%rax, %rbx
	setl	%al
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QTimer14defaultTypeForENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEE,"x"
	.linkonce discard
	.globl	_ZN6QTimer14defaultTypeForENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEE
	.def	_ZN6QTimer14defaultTypeForENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QTimer14defaultTypeForENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEE
_ZN6QTimer14defaultTypeForENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEE:
.LFB14011:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	call	_ZNSt8literals15chrono_literalsli1sIJLc50EEEENSt6chrono8durationIxSt5ratioILx1ELx1EEEEv
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rax
	movq	%rax, %rdx
	leaq	16(%rbp), %rcx
	call	_ZNSt6chronogeIxSt5ratioILx1ELx1000000000EExS1_ILx1ELx1EEEEbRKNS_8durationIT_T0_EERKNS4_IT1_T2_EE
	testb	%al, %al
	je	.L273
	movl	$1, %eax
	jmp	.L275
.L273:
	movl	$0, %eax
.L275:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA14011:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE14011-.LLSDACSB14011
.LLSDACSB14011:
.LLSDACSE14011:
	.section	.text$_ZN6QTimer14defaultTypeForENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEE,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000EEE5countEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000EEE5countEv
	.def	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000EEE5countEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000EEE5countEv
_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000EEE5countEv:
.LFB14214:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt6chrono8durationIxSt5ratioILx1ELx1EEE5countEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1EEE5countEv
	.def	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1EEE5countEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1EEE5countEv
_ZNKSt6chrono8durationIxSt5ratioILx1ELx1EEE5countEv:
.LFB14400:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIDsEC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsEC1Ev
	.def	_ZN17QArrayDataPointerIDsEC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsEC1Ev
_ZN17QArrayDataPointerIDsEC1Ev:
.LFB15316:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	movq	16(%rbp), %rax
	movq	$0, 8(%rax)
	movq	16(%rbp), %rax
	movq	$0, 16(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringEC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringEC1Ev
	.def	_ZN17QArrayDataPointerI7QStringEC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringEC1Ev
_ZN17QArrayDataPointerI7QStringEC1Ev:
.LFB15319:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	movq	16(%rbp), %rax
	movq	$0, 8(%rax)
	movq	16(%rbp), %rax
	movq	$0, 16(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
	.align 4
_ZL15PublishNavIndex:
	.long	6
	.align 4
_ZL12MoreNavIndex:
	.long	7
	.align 4
_ZL16FeedbackNavIndex:
	.long	8
_ZN3q206ranges6any_ofE:
	.space 1
_ZN3q206ranges6all_ofE:
	.space 1
_ZN3q206ranges7none_ofE:
	.space 1
	.section	.text$_ZN9QtPrivate19QVariantTypeCoercerC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate19QVariantTypeCoercerC1Ev
	.def	_ZN9QtPrivate19QVariantTypeCoercerC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate19QVariantTypeCoercerC1Ev
_ZN9QtPrivate19QVariantTypeCoercerC1Ev:
.LFB18644:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN8QVariantC1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate19QVariantTypeCoercerD1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate19QVariantTypeCoercerD1Ev
	.def	_ZN9QtPrivate19QVariantTypeCoercerD1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate19QVariantTypeCoercerD1Ev
_ZN9QtPrivate19QVariantTypeCoercerD1Ev:
.LFB18647:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIcEC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIcEC1Ev
	.def	_ZN17QArrayDataPointerIcEC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIcEC1Ev
_ZN17QArrayDataPointerIcEC1Ev:
.LFB19283:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	movq	16(%rbp), %rax
	movq	$0, 8(%rax)
	movq	16(%rbp), %rax
	movq	$0, 16(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZNK22QtMetaContainerPrivate19AssociativeIterator3keyEvENKUlPvE_clES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZNK22QtMetaContainerPrivate19AssociativeIterator3keyEvENKUlPvE_clES1_
	.def	_ZZNK22QtMetaContainerPrivate19AssociativeIterator3keyEvENKUlPvE_clES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZNK22QtMetaContainerPrivate19AssociativeIterator3keyEvENKUlPvE_clES1_
_ZZNK22QtMetaContainerPrivate19AssociativeIterator3keyEvENKUlPvE_clES1_:
.LFB19646:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNK16QMetaAssociation13keyAtIteratorEPKvPv
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZNK22QtMetaContainerPrivate24AssociativeConstIterator3keyEvENKUlPvE_clES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZNK22QtMetaContainerPrivate24AssociativeConstIterator3keyEvENKUlPvE_clES1_
	.def	_ZZNK22QtMetaContainerPrivate24AssociativeConstIterator3keyEvENKUlPvE_clES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZNK22QtMetaContainerPrivate24AssociativeConstIterator3keyEvENKUlPvE_clES1_
_ZZNK22QtMetaContainerPrivate24AssociativeConstIterator3keyEvENKUlPvE_clES1_:
.LFB19663:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNK16QMetaAssociation18keyAtConstIteratorEPKvPv
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZNK22QtMetaContainerPrivate11Association5valueERK8QVariantENKUlPvE_clES4_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZNK22QtMetaContainerPrivate11Association5valueERK8QVariantENKUlPvE_clES4_
	.def	_ZZNK22QtMetaContainerPrivate11Association5valueERK8QVariantENKUlPvE_clES4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZNK22QtMetaContainerPrivate11Association5valueERK8QVariantENKUlPvE_clES4_
_ZZNK22QtMetaContainerPrivate11Association5valueERK8QVariantENKUlPvE_clES4_:
.LFB19717:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$80, %rsp
	.seh_stackalloc	80
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QVariantTypeCoercerC1Ev
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	movq	__imp__ZNK16QMetaAssociation11keyMetaTypeEv(%rip), %rax
.LEHB7:
	call	*%rax
	movq	%rax, -8(%rbp)
	movq	32(%rbp), %rax
	movq	16(%rax), %rdx
	leaq	-8(%rbp), %rcx
	leaq	-48(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	movq	__imp__ZN9QtPrivate19QVariantTypeCoercer6coerceERK8QVariantRK9QMetaType(%rip), %rax
	call	*%rax
	movq	%rax, %rsi
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK9QIterableI16QMetaAssociationE13constIterableEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r9
	movq	%rsi, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNK16QMetaAssociation11mappedAtKeyEPKvS1_Pv
.LEHE7:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QVariantTypeCoercerD1Ev
	jmp	.L290
.L289:
	movq	%rax, %rbx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QVariantTypeCoercerD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB8:
	call	_Unwind_Resume
	nop
.LEHE8:
.L290:
	addq	$80, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA19717:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE19717-.LLSDACSB19717
.LLSDACSB19717:
	.uleb128 .LEHB7-.LFB19717
	.uleb128 .LEHE7-.LEHB7
	.uleb128 .L289-.LFB19717
	.uleb128 0
	.uleb128 .LEHB8-.LFB19717
	.uleb128 .LEHE8-.LEHB8
	.uleb128 0
	.uleb128 0
.LLSDACSE19717:
	.section	.text$_ZZNK22QtMetaContainerPrivate11Association5valueERK8QVariantENKUlPvE_clES4_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZZNK22QtMetaContainerPrivate8Sequence2atExENKUlPvE_clES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZNK22QtMetaContainerPrivate8Sequence2atExENKUlPvE_clES1_
	.def	_ZZNK22QtMetaContainerPrivate8Sequence2atExENKUlPvE_clES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZNK22QtMetaContainerPrivate8Sequence2atExENKUlPvE_clES1_
_ZZNK22QtMetaContainerPrivate8Sequence2atExENKUlPvE_clES1_:
.LFB19798:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$48, %rsp
	.seh_stackalloc	48
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	movq	__imp__ZNK13QMetaSequence18canGetValueAtIndexEv(%rip), %rax
	call	*%rax
	testb	%al, %al
	je	.L292
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	movq	(%rax), %rsi
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK9QIterableI13QMetaSequenceE13constIterableEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r9
	movq	%rsi, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZNK13QMetaSequence12valueAtIndexEPKvxPv(%rip), %rax
	call	*%rax
	jmp	.L291
.L292:
	movl	$1, %ecx
	movq	__imp__ZN9QtPrivate29warnSynthesizedIterableAccessENS_25SynthesizedAccessFunctionE(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZNK9QtPrivate23QConstPreservingPointerIvtE12constPointerEv
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZNK14QMetaContainer10constBeginEPKv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	movq	(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	__imp__ZNK14QMetaContainer20advanceConstIteratorEPvx(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	40(%rbp), %rcx
	movq	-8(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
	movq	__imp__ZNK13QMetaSequence20valueAtConstIteratorEPKvPv(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	movq	-8(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZNK14QMetaContainer20destroyConstIteratorEPKv(%rip), %rax
	call	*%rax
	nop
.L291:
	addq	$48, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZorN13AppMessageBox14StandardButtonES0_,"x"
	.linkonce discard
	.globl	_ZorN13AppMessageBox14StandardButtonES0_
	.def	_ZorN13AppMessageBox14StandardButtonES0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZorN13AppMessageBox14StandardButtonES0_
_ZorN13AppMessageBox14StandardButtonES0_:
.LFB27242:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movl	16(%rbp), %edx
	leaq	-4(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QFlagsIN13AppMessageBox14StandardButtonEEC1ES1_
	movl	24(%rbp), %edx
	leaq	-4(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK6QFlagsIN13AppMessageBox14StandardButtonEEorES1_
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK21ImportantAnnouncement7isValidEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK21ImportantAnnouncement7isValidEv
	.def	_ZNK21ImportantAnnouncement7isValidEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK21ImportantAnnouncement7isValidEv
_ZNK21ImportantAnnouncement7isValidEv:
.LFB27364:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	leaq	48(%rax), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKR7QString7trimmedEv
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	movl	%eax, %ebx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movl	%ebx, %eax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK16AnnouncementFeed9importantEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK16AnnouncementFeed9importantEv
	.def	_ZNK16AnnouncementFeed9importantEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK16AnnouncementFeed9importantEv
_ZNK16AnnouncementFeed9importantEv:
.LFB27367:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$72, %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
	.align 16
_ZN12_GLOBAL__N_1L18kJoinIpcServerNameE:
	.ascii "BlockBox-join-ipc\0"
	.align 8
_ZN12_GLOBAL__N_1L22kQuickLaunchFilePrefixE:
	.ascii "blockbox-file:\0"
	.align 2
.LC1:
	.ascii "b\0l\0o\0c\0k\0b\0o\0x\0:\0/\0/\0\0\0"
	.text
	.def	_ZN12_GLOBAL__N_119findJoinUrlArgumentERK5QListI7QStringE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_119findJoinUrlArgumentERK5QListI7QStringE
_ZN12_GLOBAL__N_119findJoinUrlArgumentERK5QListI7QStringE:
.LFB27372:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE5beginEv
	movq	%rax, -88(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE3endEv
	movq	%rax, -96(%rbp)
	jmp	.L301
.L305:
	leaq	-88(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratordeEv
	movq	%rax, -16(%rbp)
	leaq	-48(%rbp), %rax
	leaq	.LC1(%rip), %rdx
	movq	%rdx, -24(%rbp)
	movq	-24(%rbp), %rdx
	movl	$11, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	-48(%rbp), %rdx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	-80(%rbp), %rdx
	movq	-16(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZNK7QString10startsWithERKS_N2Qt15CaseSensitivityE(%rip), %rax
.LEHB9:
	call	*%rax
.LEHE9:
	movl	%eax, %ebx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	testb	%bl, %bl
	je	.L303
	movq	-16(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	jmp	.L300
.L303:
	leaq	-88(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE14const_iteratorppEv
.L301:
	movq	-96(%rbp), %rdx
	leaq	-88(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratorneES2_
	testb	%al, %al
	jne	.L305
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1Ev
	jmp	.L300
.L307:
	movq	%rax, %rbx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB10:
	call	_Unwind_Resume
.LEHE10:
.L300:
	movq	32(%rbp), %rax
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27372:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27372-.LLSDACSB27372
.LLSDACSB27372:
	.uleb128 .LEHB9-.LFB27372
	.uleb128 .LEHE9-.LEHB9
	.uleb128 .L307-.LFB27372
	.uleb128 0
	.uleb128 .LEHB10-.LFB27372
	.uleb128 .LEHE10-.LEHB10
	.uleb128 0
	.uleb128 0
.LLSDACSE27372:
	.text
	.seh_endproc
	.section .rdata,"dr"
	.align 2
.LC2:
	.ascii ".\0b\0l\0o\0c\0k\0b\0o\0x\0\0\0"
	.text
	.def	_ZN12_GLOBAL__N_127findQuickLaunchFileArgumentERK5QListI7QStringE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_127findQuickLaunchFileArgumentERK5QListI7QStringE
_ZN12_GLOBAL__N_127findQuickLaunchFileArgumentERK5QListI7QStringE:
.LFB27373:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$152, %rsp
	.seh_stackalloc	152
	leaq	144(%rsp), %rbp
	.seh_setframe	%rbp, 144
	.seh_endprologue
	movq	%rcx, 48(%rbp)
	movq	%rdx, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE5beginEv
	movq	%rax, -96(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE3endEv
	movq	%rax, -104(%rbp)
	jmp	.L309
.L324:
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratordeEv
	movq	%rax, -16(%rbp)
	movl	$0, %ebx
	movl	$0, %esi
	leaq	-81(%rbp), %rax
	movl	$45, %edx
	movq	%rax, %rcx
	call	_ZN11QLatin1CharC1Ec
	movzbl	-81(%rbp), %edx
	leaq	-84(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QCharC1I11QLatin1CharLb1EEET_
	movzwl	-84(%rbp), %edx
	movq	-16(%rbp), %rax
	movl	$1, %r8d
	movq	%rax, %rcx
	movq	__imp__ZNK7QString10startsWithE5QCharN2Qt15CaseSensitivityE(%rip), %rax
.LEHB11:
	call	*%rax
	testb	%al, %al
	jne	.L310
	leaq	-48(%rbp), %rax
	leaq	.LC2(%rip), %rdx
	movq	%rdx, -24(%rbp)
	movq	-24(%rbp), %rdx
	movl	$9, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	movl	$1, %ebx
	leaq	-48(%rbp), %rdx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	movl	$1, %esi
	leaq	-80(%rbp), %rdx
	movq	-16(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZNK7QString8endsWithERKS_N2Qt15CaseSensitivityE(%rip), %rax
	call	*%rax
.LEHE11:
	xorl	$1, %eax
	testb	%al, %al
	je	.L312
.L310:
	movl	$1, %edi
	jmp	.L313
.L312:
	movl	$0, %edi
.L313:
	testb	%sil, %sil
	je	.L314
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.L314:
	testb	%bl, %bl
	je	.L315
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
.L315:
	testb	%dil, %dil
	jne	.L331
	movq	-16(%rbp), %rdx
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QFileInfoC1ERK7QString(%rip), %rax
.LEHB12:
	call	*%rax
.LEHE12:
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZNK9QFileInfo6existsEv(%rip), %rax
.LEHB13:
	call	*%rax
	testb	%al, %al
	je	.L318
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZNK9QFileInfo6isFileEv(%rip), %rax
	call	*%rax
	testb	%al, %al
	je	.L318
	movl	$1, %eax
	jmp	.L319
.L318:
	movl	$0, %eax
.L319:
	testb	%al, %al
	je	.L320
	movq	48(%rbp), %rax
	leaq	-112(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK9QFileInfo16absoluteFilePathEv(%rip), %rax
	call	*%rax
.LEHE13:
	movl	$0, %ebx
	jmp	.L321
.L320:
	movl	$1, %ebx
.L321:
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QFileInfoD1Ev(%rip), %rax
	call	*%rax
	cmpl	$1, %ebx
	jne	.L308
	jmp	.L317
.L331:
	nop
.L317:
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE14const_iteratorppEv
.L309:
	movq	-104(%rbp), %rdx
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratorneES2_
	testb	%al, %al
	jne	.L324
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1Ev
	jmp	.L308
.L329:
	movq	%rax, %rdi
	testb	%sil, %sil
	je	.L326
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.L326:
	movq	%rdi, %rsi
	testb	%bl, %bl
	je	.L327
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
.L327:
	movq	%rsi, %rax
	movq	%rax, %rcx
.LEHB14:
	call	_Unwind_Resume
.L330:
	movq	%rax, %rbx
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QFileInfoD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.LEHE14:
.L308:
	movq	48(%rbp), %rax
	addq	$152, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27373:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27373-.LLSDACSB27373
.LLSDACSB27373:
	.uleb128 .LEHB11-.LFB27373
	.uleb128 .LEHE11-.LEHB11
	.uleb128 .L329-.LFB27373
	.uleb128 0
	.uleb128 .LEHB12-.LFB27373
	.uleb128 .LEHE12-.LEHB12
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB13-.LFB27373
	.uleb128 .LEHE13-.LEHB13
	.uleb128 .L330-.LFB27373
	.uleb128 0
	.uleb128 .LEHB14-.LFB27373
	.uleb128 .LEHE14-.LEHB14
	.uleb128 0
	.uleb128 0
.LLSDACSE27373:
	.text
	.seh_endproc
	.def	_ZN12_GLOBAL__N_124forwardToRunningInstanceERK7QString;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_124forwardToRunningInstanceERK7QString
_ZN12_GLOBAL__N_124forwardToRunningInstanceERK7QString:
.LFB27374:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$200, %rsp
	.seh_stackalloc	200
	leaq	192(%rsp), %rbp
	.seh_setframe	%rbp, 192
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	leaq	-144(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	movq	__imp__ZN12QLocalSocketC1EP7QObject(%rip), %rax
.LEHB15:
	call	*%rax
.LEHE15:
	leaq	-116(%rbp), %rax
	movl	$3, %edx
	movq	%rax, %rcx
	call	_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEC1ES1_
	leaq	-80(%rbp), %rax
	leaq	_ZN12_GLOBAL__N_1L18kJoinIpcServerNameE(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1ILy18EEERAT__Kc
	leaq	-112(%rbp), %rcx
	movq	-80(%rbp), %rax
	movq	-72(%rbp), %rdx
	movq	%rax, -160(%rbp)
	movq	%rdx, -152(%rbp)
	leaq	-160(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZN7QString10fromLatin1E14QByteArrayView(%rip), %rax
.LEHB16:
	call	*%rax
.LEHE16:
	movl	-116(%rbp), %ecx
	leaq	-112(%rbp), %rdx
	leaq	-144(%rbp), %rax
	movl	%ecx, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN12QLocalSocket15connectToServerERK7QString6QFlagsIN13QIODeviceBase12OpenModeFlagEE(%rip), %rax
.LEHB17:
	call	*%rax
.LEHE17:
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-144(%rbp), %rax
	movl	$500, %edx
	movq	%rax, %rcx
	movq	__imp__ZN12QLocalSocket16waitForConnectedEi(%rip), %rax
.LEHB18:
	call	*%rax
	xorl	$1, %eax
	testb	%al, %al
	je	.L333
	movl	$0, %ebx
	jmp	.L334
.L333:
	leaq	-32(%rbp), %rax
	movq	32(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZNKR7QString6toUtf8Ev
.LEHE18:
	leaq	-64(%rbp), %rax
	leaq	-32(%rbp), %rdx
	movl	$10, %r8d
	movq	%rax, %rcx
.LEHB19:
	call	_ZplO10QByteArrayc
.LEHE19:
	leaq	-64(%rbp), %rdx
	leaq	-144(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QIODevice5writeERK10QByteArray(%rip), %rax
.LEHB20:
	call	*%rax
.LEHE20:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	leaq	-144(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN12QLocalSocket5flushEv(%rip), %rax
.LEHB21:
	call	*%rax
	leaq	-144(%rbp), %rax
	movl	$500, %edx
	movq	%rax, %rcx
	movq	__imp__ZN12QLocalSocket19waitForBytesWrittenEi(%rip), %rax
	call	*%rax
.LEHE21:
	movl	%eax, %ebx
	nop
.L334:
	leaq	-144(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN12QLocalSocketD1Ev(%rip), %rax
	call	*%rax
	movl	%ebx, %eax
	jmp	.L344
.L340:
	movq	%rax, %rbx
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L337
.L343:
	movq	%rax, %rbx
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	jmp	.L339
.L342:
	movq	%rax, %rbx
.L339:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	jmp	.L337
.L341:
	movq	%rax, %rbx
.L337:
	leaq	-144(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN12QLocalSocketD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB22:
	call	_Unwind_Resume
.LEHE22:
.L344:
	addq	$200, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27374:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27374-.LLSDACSB27374
.LLSDACSB27374:
	.uleb128 .LEHB15-.LFB27374
	.uleb128 .LEHE15-.LEHB15
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB16-.LFB27374
	.uleb128 .LEHE16-.LEHB16
	.uleb128 .L341-.LFB27374
	.uleb128 0
	.uleb128 .LEHB17-.LFB27374
	.uleb128 .LEHE17-.LEHB17
	.uleb128 .L340-.LFB27374
	.uleb128 0
	.uleb128 .LEHB18-.LFB27374
	.uleb128 .LEHE18-.LEHB18
	.uleb128 .L341-.LFB27374
	.uleb128 0
	.uleb128 .LEHB19-.LFB27374
	.uleb128 .LEHE19-.LEHB19
	.uleb128 .L342-.LFB27374
	.uleb128 0
	.uleb128 .LEHB20-.LFB27374
	.uleb128 .LEHE20-.LEHB20
	.uleb128 .L343-.LFB27374
	.uleb128 0
	.uleb128 .LEHB21-.LFB27374
	.uleb128 .LEHE21-.LEHB21
	.uleb128 .L341-.LFB27374
	.uleb128 0
	.uleb128 .LEHB22-.LFB27374
	.uleb128 .LEHE22-.LEHB22
	.uleb128 0
	.uleb128 0
.LLSDACSE27374:
	.text
	.seh_endproc
	.section .rdata,"dr"
	.align 2
.LC3:
	.ascii "\"\0%\0"
	.ascii "1\0\"\0 \0\"\0%\0"
	.ascii "2\0\"\0\0\0"
	.align 2
.LC4:
	.ascii "%\0"
	.ascii "1\0\0\0"
	.align 8
.LC5:
	.ascii "S\0o\0f\0t\0w\0a\0r\0e\0\\\0C\0l\0a\0s\0s\0e\0s\0\\\0b\0l\0o\0c\0k\0b\0o\0x\0\0\0"
	.align 2
.LC6:
	.ascii "U\0R\0L\0 \0P\0r\0o\0t\0o\0c\0o\0l\0\0\0"
	.align 8
.LC7:
	.ascii "S\0o\0f\0t\0w\0a\0r\0e\0\\\0C\0l\0a\0s\0s\0e\0s\0\\\0b\0l\0o\0c\0k\0b\0o\0x\0\\\0s\0h\0e\0l\0l\0\\\0o\0p\0e\0n\0\\\0c\0o\0m\0m\0a\0n\0d\0\0\0"
	.text
	.def	_ZN12_GLOBAL__N_125registerBlockboxUrlSchemeEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_125registerBlockboxUrlSchemeEv
_ZN12_GLOBAL__N_125registerBlockboxUrlSchemeEv:
.LFB27375:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$376, %rsp
	.seh_stackalloc	376
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	leaq	64(%rbp), %rax
	leaq	.LC3(%rip), %rdx
	movq	%rdx, 224(%rbp)
	movq	224(%rbp), %rdx
	movl	$9, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	64(%rbp), %rdx
	leaq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	128(%rbp), %rax
	leaq	.LC4(%rip), %rdx
	movq	%rdx, 232(%rbp)
	movq	232(%rbp), %rdx
	movl	$2, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	128(%rbp), %rdx
	leaq	96(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	192(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication19applicationFilePathEv(%rip), %rax
.LEHB23:
	call	*%rax
.LEHE23:
	leaq	160(%rbp), %rax
	leaq	192(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN4QDir18toNativeSeparatorsERK7QString(%rip), %rax
.LEHB24:
	call	*%rax
.LEHE24:
	movq	%rbp, %rax
	leaq	96(%rbp), %r8
	leaq	160(%rbp), %rcx
	leaq	32(%rbp), %rdx
	movq	%r8, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB25:
	call	_ZNK7QString3argIJS_S_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS7_14QAnyStringViewEEEEES_E4typeEDpOS7_
.LEHE25:
	leaq	160(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	192(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	96(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	$0, -8(%rbp)
	movq	$0, 64(%rsp)
	leaq	-8(%rbp), %rax
	movq	%rax, 56(%rsp)
	movq	$0, 48(%rsp)
	movl	$2, 40(%rsp)
	movl	$0, 32(%rsp)
	movl	$0, %r9d
	movl	$0, %r8d
	leaq	.LC5(%rip), %rax
	movq	%rax, %rdx
	movq	$-2147483647, %rcx
	movq	__imp_RegCreateKeyExW(%rip), %rax
.LEHB26:
	call	*%rax
	testl	%eax, %eax
	sete	%al
	testb	%al, %al
	je	.L348
	movw	$0, -10(%rbp)
	movq	-8(%rbp), %rax
	movl	$2, 40(%rsp)
	leaq	-10(%rbp), %rdx
	movq	%rdx, 32(%rsp)
	movl	$1, %r9d
	movl	$0, %r8d
	leaq	.LC6(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp_RegSetValueExW(%rip), %rax
	call	*%rax
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp_RegCloseKey(%rip), %rax
	call	*%rax
.L348:
	movq	$0, 64(%rsp)
	leaq	-8(%rbp), %rax
	movq	%rax, 56(%rsp)
	movq	$0, 48(%rsp)
	movl	$2, 40(%rsp)
	movl	$0, 32(%rsp)
	movl	$0, %r9d
	movl	$0, %r8d
	leaq	.LC7(%rip), %rax
	movq	%rax, %rdx
	movq	$-2147483647, %rcx
	movq	__imp_RegCreateKeyExW(%rip), %rax
	call	*%rax
	testl	%eax, %eax
	sete	%al
	testb	%al, %al
	je	.L349
	leaq	-48(%rbp), %rax
	movq	%rbp, %rdx
	movq	%rax, %rcx
	call	_ZNK7QString12toStdWStringB5cxx11Ev
.LEHE26:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEE4sizeEv
	addq	$1, %rax
	leal	(%rax,%rax), %ebx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEE5c_strEv
	movq	%rax, %rdx
	movq	-8(%rbp), %rax
	movl	%ebx, 40(%rsp)
	movq	%rdx, 32(%rsp)
	movl	$1, %r9d
	movl	$0, %r8d
	movl	$0, %edx
	movq	%rax, %rcx
	movq	__imp_RegSetValueExW(%rip), %rax
.LEHB27:
	call	*%rax
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp_RegCloseKey(%rip), %rax
	call	*%rax
.LEHE27:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEED1Ev
.L349:
	movq	%rbp, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L360
.L357:
	movq	%rax, %rbx
	leaq	160(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L351
.L356:
	movq	%rax, %rbx
.L351:
	leaq	192(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L352
.L355:
	movq	%rax, %rbx
.L352:
	leaq	96(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB28:
	call	_Unwind_Resume
.L359:
	movq	%rax, %rbx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEED1Ev
	jmp	.L354
.L358:
	movq	%rax, %rbx
.L354:
	movq	%rbp, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
	nop
.LEHE28:
.L360:
	addq	$376, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27375:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27375-.LLSDACSB27375
.LLSDACSB27375:
	.uleb128 .LEHB23-.LFB27375
	.uleb128 .LEHE23-.LEHB23
	.uleb128 .L355-.LFB27375
	.uleb128 0
	.uleb128 .LEHB24-.LFB27375
	.uleb128 .LEHE24-.LEHB24
	.uleb128 .L356-.LFB27375
	.uleb128 0
	.uleb128 .LEHB25-.LFB27375
	.uleb128 .LEHE25-.LEHB25
	.uleb128 .L357-.LFB27375
	.uleb128 0
	.uleb128 .LEHB26-.LFB27375
	.uleb128 .LEHE26-.LEHB26
	.uleb128 .L358-.LFB27375
	.uleb128 0
	.uleb128 .LEHB27-.LFB27375
	.uleb128 .LEHE27-.LEHB27
	.uleb128 .L359-.LFB27375
	.uleb128 0
	.uleb128 .LEHB28-.LFB27375
	.uleb128 .LEHE28-.LEHB28
	.uleb128 0
	.uleb128 0
.LLSDACSE27375:
	.text
	.seh_endproc
	.section .rdata,"dr"
	.align 8
.LC8:
	.ascii "announcement/important_dismissed_id\0"
	.text
	.def	_ZN12_GLOBAL__N_132isImportantAnnouncementDismissedERK7QString;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_132isImportantAnnouncementDismissedERK7QString
_ZN12_GLOBAL__N_132isImportantAnnouncementDismissedERK7QString:
.LFB27376:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%r13
	.seh_pushreg	%r13
	pushq	%r12
	.seh_pushreg	%r12
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$168, %rsp
	.seh_stackalloc	168
	leaq	160(%rsp), %rbp
	.seh_setframe	%rbp, 160
	.seh_endprologue
	movq	%rcx, 64(%rbp)
	movl	$0, %ebx
	movl	$0, %esi
	movl	$0, %edi
	movl	$0, %r12d
	movq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L362
.LEHB29:
	call	_ZN15SettingsManager8instanceEv
	movq	%rax, %r13
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN8QVariantC1Ev
	movl	$1, %ebx
	leaq	-32(%rbp), %rax
	leaq	.LC8(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
	movl	$1, %esi
	leaq	-96(%rbp), %rax
	leaq	-64(%rbp), %rcx
	leaq	-32(%rbp), %rdx
	movq	%rcx, %r9
	movq	%rdx, %r8
	movq	%r13, %rdx
	movq	%rax, %rcx
	call	_ZNK15SettingsManager11getPropertyERK7QStringRK8QVariant
	movl	$1, %edi
	leaq	-128(%rbp), %rax
	leaq	-96(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK8QVariant8toStringEv(%rip), %rax
	call	*%rax
.LEHE29:
	movl	$1, %r12d
	movq	64(%rbp), %rdx
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZeqRK7QStringS1_
	testb	%al, %al
	je	.L362
	movl	$1, %r13d
	jmp	.L363
.L362:
	movl	$0, %r13d
.L363:
	nop
	testb	%r12b, %r12b
	je	.L364
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.L364:
	testb	%dil, %dil
	je	.L365
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
.L365:
	testb	%sil, %sil
	je	.L366
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.L366:
	testb	%bl, %bl
	je	.L368
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
.L368:
	movl	%r13d, %eax
	jmp	.L375
.L374:
	movq	%rax, %r13
	testb	%r12b, %r12b
	je	.L370
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.L370:
	movq	%r13, %r12
	testb	%dil, %dil
	je	.L371
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
.L371:
	movq	%r12, %rdi
	testb	%sil, %sil
	je	.L372
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.L372:
	movq	%rdi, %rsi
	testb	%bl, %bl
	je	.L373
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
.L373:
	movq	%rsi, %rax
	movq	%rax, %rcx
.LEHB30:
	call	_Unwind_Resume
.LEHE30:
.L375:
	addq	$168, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%r12
	popq	%r13
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27376:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27376-.LLSDACSB27376
.LLSDACSB27376:
	.uleb128 .LEHB29-.LFB27376
	.uleb128 .LEHE29-.LEHB29
	.uleb128 .L374-.LFB27376
	.uleb128 0
	.uleb128 .LEHB30-.LFB27376
	.uleb128 .LEHE30-.LEHB30
	.uleb128 0
	.uleb128 0
.LLSDACSE27376:
	.text
	.seh_endproc
	.def	_ZN12_GLOBAL__N_128dismissImportantAnnouncementERK7QString;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_128dismissImportantAnnouncementERK7QString
_ZN12_GLOBAL__N_128dismissImportantAnnouncementERK7QString:
.LFB27377:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$104, %rsp
	.seh_stackalloc	104
	leaq	96(%rsp), %rbp
	.seh_setframe	%rbp, 96
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L382
.LEHB31:
	call	_ZN15SettingsManager8instanceEv
.LEHE31:
	movq	%rax, %rbx
	movq	32(%rbp), %rdx
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1ERK7QString(%rip), %rax
	call	*%rax
	leaq	-32(%rbp), %rax
	leaq	.LC8(%rip), %rdx
	movq	%rax, %rcx
.LEHB32:
	call	_ZN7QStringC1EPKc
.LEHE32:
	leaq	-64(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB33:
	call	_ZN15SettingsManager11setPropertyERK7QStringRK8QVariant
.LEHE33:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	jmp	.L382
.L381:
	movq	%rax, %rbx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L379
.L380:
	movq	%rax, %rbx
.L379:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB34:
	call	_Unwind_Resume
.LEHE34:
.L382:
	nop
	addq	$104, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27377:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27377-.LLSDACSB27377
.LLSDACSB27377:
	.uleb128 .LEHB31-.LFB27377
	.uleb128 .LEHE31-.LEHB31
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB32-.LFB27377
	.uleb128 .LEHE32-.LEHB32
	.uleb128 .L380-.LFB27377
	.uleb128 0
	.uleb128 .LEHB33-.LFB27377
	.uleb128 .LEHE33-.LEHB33
	.uleb128 .L381-.LFB27377
	.uleb128 0
	.uleb128 .LEHB34-.LFB27377
	.uleb128 .LEHE34-.LEHB34
	.uleb128 0
	.uleb128 0
.LLSDACSE27377:
	.text
	.seh_endproc
	.section .rdata,"dr"
.LC9:
	.ascii "\351\207\215\350\246\201\345\205\254\345\221\212\0"
.LC10:
	.ascii "MainWindow\0"
	.align 2
.LC11:
	.ascii "\12\0\12\0[\0%\0"
	.ascii "1\0]\0(\0%\0"
	.ascii "2\0)\0\0\0"
.LC12:
	.ascii "\346\237\245\347\234\213\350\257\246\346\203\205\0"
.LC13:
	.ascii "\344\270\215\345\206\215\345\274\271\345\207\272\350\277\231\346\235\241\345\205\254\345\221\212\0"
.LC14:
	.ascii "\346\210\221\347\237\245\351\201\223\344\272\206\0"
	.text
	.def	_ZN12_GLOBAL__N_125showImportantAnnouncementEP7QWidgetRK21ImportantAnnouncement;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_125showImportantAnnouncementEP7QWidgetRK21ImportantAnnouncement
_ZN12_GLOBAL__N_125showImportantAnnouncementEP7QWidgetRK21ImportantAnnouncement:
.LFB27378:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$728, %rsp
	.seh_stackalloc	728
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 624(%rbp)
	movq	%rdx, 632(%rbp)
	movq	624(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
.LEHB35:
	call	_ZN13AppMessageBoxC1EP7QWidget
.LEHE35:
	leaq	304(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC9(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
.LEHB36:
	call	*%rax
.LEHE36:
	leaq	304(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
.LEHB37:
	call	_ZN13AppMessageBox14setWindowTitleERK7QString
.LEHE37:
	leaq	304(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-16(%rbp), %rax
	movl	$2, %edx
	movq	%rax, %rcx
.LEHB38:
	call	_ZN13AppMessageBox7setIconENS_4IconE
	movq	632(%rbp), %rax
	leaq	24(%rax), %rdx
	leaq	336(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKR7QString7trimmedEv
.LEHE38:
	leaq	336(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	testb	%al, %al
	je	.L384
	leaq	-48(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC9(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
.LEHB39:
	call	*%rax
.LEHE39:
	jmp	.L385
.L384:
	movq	632(%rbp), %rax
	leaq	24(%rax), %rdx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
.L385:
	leaq	336(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-48(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
.LEHB40:
	call	_ZN13AppMessageBox7setTextERK7QString
.LEHE40:
	movq	632(%rbp), %rax
	leaq	48(%rax), %rdx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	632(%rbp), %rax
	leaq	72(%rax), %rdx
	leaq	368(%rbp), %rax
	movq	%rax, %rcx
.LEHB41:
	call	_ZNKR7QString7trimmedEv
.LEHE41:
	leaq	368(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	movl	%eax, %ebx
	leaq	368(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	testb	%bl, %bl
	je	.L386
	leaq	464(%rbp), %rax
	leaq	.LC11(%rip), %rdx
	movq	%rdx, 584(%rbp)
	movq	584(%rbp), %rdx
	movl	$10, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	464(%rbp), %rdx
	leaq	432(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	movq	632(%rbp), %rax
	leaq	72(%rax), %rbx
	leaq	496(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC12(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
.LEHB42:
	call	*%rax
.LEHE42:
	leaq	400(%rbp), %rax
	leaq	496(%rbp), %rcx
	leaq	432(%rbp), %rdx
	movq	%rbx, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB43:
	call	_ZNK7QString3argIJS_RKS_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS9_14QAnyStringViewEEEEES_E4typeEDpOS9_
.LEHE43:
	leaq	400(%rbp), %rdx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
.LEHB44:
	call	_ZN7QStringpLERKS_
.LEHE44:
	leaq	400(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	496(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	432(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	464(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
.L386:
	leaq	-80(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
.LEHB45:
	call	_ZN13AppMessageBox22setInformativeMarkdownERK7QString
	leaq	-16(%rbp), %rax
	movl	$760, %r8d
	movl	$560, %edx
	movq	%rax, %rcx
	call	_ZN13AppMessageBox17setCardWidthRangeEii
	leaq	-16(%rbp), %rax
	movl	$440, %r8d
	movl	$180, %edx
	movq	%rax, %rcx
	call	_ZN13AppMessageBox25setInfoBrowserHeightRangeEii
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN13AppMessageBox23setInfoBrowserFullWidthEv
	leaq	528(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC13(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
	call	*%rax
.LEHE45:
	leaq	528(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
.LEHB46:
	call	_ZN13AppMessageBox11setCheckBoxERK7QStringb
.LEHE46:
	leaq	528(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	556(%rbp), %rax
	movl	$1024, %edx
	movq	%rax, %rcx
	call	_ZN6QFlagsIN13AppMessageBox14StandardButtonEEC1ES1_
	movl	556(%rbp), %edx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
.LEHB47:
	call	_ZN13AppMessageBox18setStandardButtonsE6QFlagsINS_14StandardButtonEE
	leaq	560(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC14(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
	call	*%rax
.LEHE47:
	leaq	560(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rdx, %r8
	movl	$1024, %edx
	movq	%rax, %rcx
.LEHB48:
	call	_ZN13AppMessageBox13setButtonTextENS_14StandardButtonERK7QString
.LEHE48:
	leaq	560(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
.LEHB49:
	call	_ZN13AppMessageBox4execEv
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK13AppMessageBox17isCheckBoxCheckedEv
	testb	%al, %al
	je	.L388
	movq	632(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN12_GLOBAL__N_128dismissImportantAnnouncementERK7QString
.LEHE49:
.L388:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN13AppMessageBoxD1Ev
	jmp	.L409
.L399:
	movq	%rax, %rbx
	leaq	304(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L390
.L401:
	movq	%rax, %rbx
	leaq	336(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L390
.L406:
	movq	%rax, %rbx
	leaq	400(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L393
.L405:
	movq	%rax, %rbx
.L393:
	leaq	496(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L394
.L404:
	movq	%rax, %rbx
.L394:
	leaq	432(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	464(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	jmp	.L395
.L407:
	movq	%rax, %rbx
	leaq	528(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L395
.L408:
	movq	%rax, %rbx
	leaq	560(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L395
.L403:
	movq	%rax, %rbx
.L395:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L398
.L402:
	movq	%rax, %rbx
.L398:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L390
.L400:
	movq	%rax, %rbx
.L390:
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN13AppMessageBoxD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB50:
	call	_Unwind_Resume
	nop
.LEHE50:
.L409:
	addq	$728, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27378:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27378-.LLSDACSB27378
.LLSDACSB27378:
	.uleb128 .LEHB35-.LFB27378
	.uleb128 .LEHE35-.LEHB35
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB36-.LFB27378
	.uleb128 .LEHE36-.LEHB36
	.uleb128 .L400-.LFB27378
	.uleb128 0
	.uleb128 .LEHB37-.LFB27378
	.uleb128 .LEHE37-.LEHB37
	.uleb128 .L399-.LFB27378
	.uleb128 0
	.uleb128 .LEHB38-.LFB27378
	.uleb128 .LEHE38-.LEHB38
	.uleb128 .L400-.LFB27378
	.uleb128 0
	.uleb128 .LEHB39-.LFB27378
	.uleb128 .LEHE39-.LEHB39
	.uleb128 .L401-.LFB27378
	.uleb128 0
	.uleb128 .LEHB40-.LFB27378
	.uleb128 .LEHE40-.LEHB40
	.uleb128 .L402-.LFB27378
	.uleb128 0
	.uleb128 .LEHB41-.LFB27378
	.uleb128 .LEHE41-.LEHB41
	.uleb128 .L403-.LFB27378
	.uleb128 0
	.uleb128 .LEHB42-.LFB27378
	.uleb128 .LEHE42-.LEHB42
	.uleb128 .L404-.LFB27378
	.uleb128 0
	.uleb128 .LEHB43-.LFB27378
	.uleb128 .LEHE43-.LEHB43
	.uleb128 .L405-.LFB27378
	.uleb128 0
	.uleb128 .LEHB44-.LFB27378
	.uleb128 .LEHE44-.LEHB44
	.uleb128 .L406-.LFB27378
	.uleb128 0
	.uleb128 .LEHB45-.LFB27378
	.uleb128 .LEHE45-.LEHB45
	.uleb128 .L403-.LFB27378
	.uleb128 0
	.uleb128 .LEHB46-.LFB27378
	.uleb128 .LEHE46-.LEHB46
	.uleb128 .L407-.LFB27378
	.uleb128 0
	.uleb128 .LEHB47-.LFB27378
	.uleb128 .LEHE47-.LEHB47
	.uleb128 .L403-.LFB27378
	.uleb128 0
	.uleb128 .LEHB48-.LFB27378
	.uleb128 .LEHE48-.LEHB48
	.uleb128 .L408-.LFB27378
	.uleb128 0
	.uleb128 .LEHB49-.LFB27378
	.uleb128 .LEHE49-.LEHB49
	.uleb128 .L403-.LFB27378
	.uleb128 0
	.uleb128 .LEHB50-.LFB27378
	.uleb128 .LEHE50-.LEHB50
	.uleb128 0
	.uleb128 0
.LLSDACSE27378:
	.text
	.seh_endproc
	.section	.text$_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EED2Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EED2Ev
	.def	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EED2Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EED2Ev
_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB27382:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt10shared_ptrIbED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt10shared_ptrIbED1Ev
	.def	_ZNSt10shared_ptrIbED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt10shared_ptrIbED1Ev
_ZNSt10shared_ptrIbED1Ev:
.LFB27385:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EED2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE_clEv
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE_clEv:
.LFB27386:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv
	movzbl	(%rax), %eax
	testb	%al, %al
	jne	.L415
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv
	movb	$1, (%rax)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNKSt8functionIFvvEEcvbEv
	testb	%al, %al
	je	.L412
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNKSt8functionIFvvEEclEv
	jmp	.L412
.L415:
	nop
.L412:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ERKS2_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ERKS2_
	.def	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ERKS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ERKS2_
_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ERKS2_:
.LFB27390:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	24(%rbp), %rdx
	addq	$8, %rdx
	movq	%rax, %rcx
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt10shared_ptrIbEC1ERKS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt10shared_ptrIbEC1ERKS0_
	.def	_ZNSt10shared_ptrIbEC1ERKS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt10shared_ptrIbEC1ERKS0_
_ZNSt10shared_ptrIbEC1ERKS0_:
.LFB27393:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ERKS2_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt8functionIFvvEED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt8functionIFvvEED1Ev
	.def	_ZNSt8functionIFvvEED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt8functionIFvvEED1Ev
_ZNSt8functionIFvvEED1Ev:
.LFB27396:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_baseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D2Ev
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D2Ev:
.LFB27398:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D1Ev,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D2Ev
	.section	.text$_ZN21ImportantAnnouncementC1ERKS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN21ImportantAnnouncementC1ERKS_
	.def	_ZN21ImportantAnnouncementC1ERKS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN21ImportantAnnouncementC1ERKS_
_ZN21ImportantAnnouncementC1ERKS_:
.LFB27403:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	16(%rbp), %rax
	addq	$24, %rax
	movq	24(%rbp), %rdx
	addq	$24, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	16(%rbp), %rax
	addq	$48, %rax
	movq	24(%rbp), %rdx
	addq	$48, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	16(%rbp), %rax
	addq	$72, %rax
	movq	24(%rbp), %rdx
	addq	$72, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	16(%rbp), %rax
	addq	$96, %rax
	movq	24(%rbp), %rdx
	addq	$96, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN21ImportantAnnouncementD1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN21ImportantAnnouncementD1Ev
	.def	_ZN21ImportantAnnouncementD1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN21ImportantAnnouncementD1Ev
_ZN21ImportantAnnouncementD1Ev:
.LFB27406:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$96, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	16(%rbp), %rax
	addq	$72, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	16(%rbp), %rax
	addq	$48, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	16(%rbp), %rax
	addq	$24, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE0_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE0_clEv
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE0_clEv:
.LFB27400:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$168, %rsp
	.seh_stackalloc	168
	leaq	160(%rsp), %rbp
	.seh_setframe	%rbp, 160
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv
	movzbl	(%rax), %eax
	testb	%al, %al
	je	.L423
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
.LEHB51:
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE_clEv
.LEHE51:
	jmp	.L422
.L423:
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK16AnnouncementFeed9importantEv
	movq	%rax, %rdx
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN21ImportantAnnouncementC1ERKS_
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
.LEHB52:
	call	_ZNK21ImportantAnnouncement7isValidEv
	xorl	$1, %eax
	testb	%al, %al
	jne	.L425
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN12_GLOBAL__N_132isImportantAnnouncementDismissedERK7QString
	testb	%al, %al
	je	.L426
.L425:
	movl	$1, %eax
	jmp	.L427
.L426:
	movl	$0, %eax
.L427:
	testb	%al, %al
	je	.L428
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE_clEv
	movl	$0, %ebx
	jmp	.L429
.L428:
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv
	movb	$1, (%rax)
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	leaq	-128(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN12_GLOBAL__N_125showImportantAnnouncementEP7QWidgetRK21ImportantAnnouncement
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE_clEv
.LEHE52:
	movl	$1, %ebx
.L429:
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN21ImportantAnnouncementD1Ev
	cmpl	$1, %ebx
	jmp	.L422
.L432:
	movq	%rax, %rbx
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN21ImportantAnnouncementD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB53:
	call	_Unwind_Resume
	nop
.LEHE53:
.L422:
	addq	$168, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27400:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27400-.LLSDACSB27400
.LLSDACSB27400:
	.uleb128 .LEHB51-.LFB27400
	.uleb128 .LEHE51-.LEHB51
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB52-.LFB27400
	.uleb128 .LEHE52-.LEHB52
	.uleb128 .L432-.LFB27400
	.uleb128 0
	.uleb128 .LEHB53-.LFB27400
	.uleb128 .LEHE53-.LEHB53
	.uleb128 0
	.uleb128 0
.LLSDACSE27400:
	.text
	.seh_endproc
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C2ERKS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C2ERKS7_
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C2ERKS7_:
.LFB27408:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	40(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbEC1ERKS0_
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	40(%rbp), %rdx
	addq	$16, %rdx
	movq	%rax, %rcx
.LEHB54:
	call	_ZNSt8functionIFvvEEC1ERKS1_
.LEHE54:
	jmp	.L436
.L435:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB55:
	call	_Unwind_Resume
	nop
.LEHE55:
.L436:
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27408:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27408-.LLSDACSB27408
.LLSDACSB27408:
	.uleb128 .LEHB54-.LFB27408
	.uleb128 .LEHE54-.LEHB54
	.uleb128 .L435-.LFB27408
	.uleb128 0
	.uleb128 .LEHB55-.LFB27408
	.uleb128 .LEHE55-.LEHB55
	.uleb128 0
	.uleb128 0
.LLSDACSE27408:
	.text
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C1ERKS7_;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C1ERKS7_,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C2ERKS7_
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_D2Ev
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_D2Ev:
.LFB27411:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D1Ev
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_D1Ev,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_D2Ev
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlbE_clEb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlbE_clEb
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlbE_clEb:
.LFB27413:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, %eax
	movb	%al, 24(%rbp)
	movzbl	24(%rbp), %eax
	xorl	$1, %eax
	testb	%al, %al
	je	.L440
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE0_clEv
.L440:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C2ERKS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C2ERKS7_
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C2ERKS7_:
.LFB27415:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, (%rax)
	movq	40(%rbp), %rax
	movq	8(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	40(%rbp), %rdx
	addq	$16, %rdx
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbEC1ERKS0_
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	40(%rbp), %rdx
	addq	$32, %rdx
	movq	%rax, %rcx
.LEHB56:
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C1ERKS7_
.LEHE56:
	jmp	.L444
.L443:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB57:
	call	_Unwind_Resume
	nop
.LEHE57:
.L444:
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27415:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27415-.LLSDACSB27415
.LLSDACSB27415:
	.uleb128 .LEHB56-.LFB27415
	.uleb128 .LEHE56-.LEHB56
	.uleb128 .L443-.LFB27415
	.uleb128 0
	.uleb128 .LEHB57-.LFB27415
	.uleb128 .LEHE57-.LEHB57
	.uleb128 0
	.uleb128 0
.LLSDACSE27415:
	.text
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C1ERKS7_;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C1ERKS7_,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C2ERKS7_
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_D2Ev
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_D2Ev:
.LFB27418:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_D1Ev,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_D2Ev
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_PKcESt26is_member_function_pointerIS9_EEE:
	.space 1
	.text
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE1_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE1_clEv
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE1_clEv:
.LFB27420:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$168, %rsp
	.seh_stackalloc	168
	leaq	160(%rsp), %rbp
	.seh_setframe	%rbp, 160
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv
	movzbl	(%rax), %eax
	testb	%al, %al
	jne	.L447
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv
	movzbl	(%rax), %eax
	testb	%al, %al
	je	.L448
.L447:
	movl	$1, %eax
	jmp	.L449
.L448:
	movl	$0, %eax
.L449:
	testb	%al, %al
	jne	.L460
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK16AnnouncementFeed9importantEv
	movq	%rax, %rdx
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN21ImportantAnnouncementC1ERKS_
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
.LEHB58:
	call	_ZNK21ImportantAnnouncement7isValidEv
	xorl	$1, %eax
	testb	%al, %al
	jne	.L452
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN12_GLOBAL__N_132isImportantAnnouncementDismissedERK7QString
	testb	%al, %al
	je	.L453
.L452:
	movl	$1, %eax
	jmp	.L454
.L453:
	movl	$0, %eax
.L454:
	testb	%al, %al
	je	.L455
	movl	$0, %ebx
	jmp	.L456
.L455:
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv
	movb	$1, (%rax)
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	leaq	-128(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN12_GLOBAL__N_125showImportantAnnouncementEP7QWidgetRK21ImportantAnnouncement
	movq	32(%rbp), %rax
	addq	$48, %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE_clEv
.LEHE58:
	movl	$1, %ebx
.L456:
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN21ImportantAnnouncementD1Ev
	cmpl	$1, %ebx
	jmp	.L446
.L459:
	movq	%rax, %rbx
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN21ImportantAnnouncementD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB59:
	call	_Unwind_Resume
.LEHE59:
.L460:
	nop
.L446:
	addq	$168, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27420:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27420-.LLSDACSB27420
.LLSDACSB27420:
	.uleb128 .LEHB58-.LFB27420
	.uleb128 .LEHE58-.LEHB58
	.uleb128 .L459-.LFB27420
	.uleb128 0
	.uleb128 .LEHB59-.LFB27420
	.uleb128 .LEHE59-.LEHB59
	.uleb128 0
	.uleb128 0
.LLSDACSE27420:
	.text
	.seh_endproc
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_D2Ev
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_D2Ev:
.LFB27422:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$48, %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D1Ev
	movq	16(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_D1Ev,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_D2Ev
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_PKcESt26is_member_function_pointerIS9_EEE:
	.space 1
	.text
	.def	_ZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEE
_ZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEE:
.LFB27379:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%r12
	.seh_pushreg	%r12
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$432, %rsp
	.seh_stackalloc	432
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 352(%rbp)
	movq	%rdx, 360(%rbp)
.LEHB60:
	call	_ZN16AnnouncementFeed8instanceEv
	movq	%rax, 296(%rbp)
	movb	$0, 102(%rbp)
	leaq	80(%rbp), %rax
	leaq	102(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZSt11make_sharedIbJbEESt10shared_ptrINSt9enable_ifIXntsrSt8is_arrayIT_E5valueES3_E4typeEEDpOT0_
.LEHE60:
	movb	$0, 103(%rbp)
	leaq	64(%rbp), %rax
	leaq	103(%rbp), %rdx
	movq	%rax, %rcx
.LEHB61:
	call	_ZSt11make_sharedIbJbEESt10shared_ptrINSt9enable_ifIXntsrSt8is_arrayIT_E5valueES3_E4typeEEDpOT0_
.LEHE61:
	leaq	80(%rbp), %rdx
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbEC1ERKS0_
	movl	$1, %r12d
	movq	360(%rbp), %rax
	leaq	16(%rbp), %rdx
	leaq	16(%rdx), %rcx
	movq	%rax, %rdx
.LEHB62:
	call	_ZNSt8functionIFvvEEC1ERKS1_
.LEHE62:
	movq	296(%rbp), %rax
	movq	%rax, -64(%rbp)
	movq	352(%rbp), %rax
	movq	%rax, -56(%rbp)
	leaq	64(%rbp), %rax
	leaq	-64(%rbp), %rdx
	leaq	16(%rdx), %rcx
	movq	%rax, %rdx
	call	_ZNSt10shared_ptrIbEC1ERKS0_
	movl	$1, %r12d
	leaq	16(%rbp), %rax
	leaq	-64(%rbp), %rdx
	leaq	32(%rdx), %rcx
	movq	%rax, %rdx
.LEHB63:
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C1ERKS7_
.LEHE63:
	leaq	-64(%rbp), %rdx
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
.LEHB64:
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C1ERKS7_
.LEHE64:
	movq	.refptr._ZN16AnnouncementFeed14loadingChangedEb(%rip), %rsi
	movl	$0, %edi
	leaq	104(%rbp), %rax
	movq	%rsi, -80(%rbp)
	movq	%rdi, -72(%rbp)
	movq	352(%rbp), %r9
	leaq	-80(%rbp), %r8
	movq	296(%rbp), %rdx
	movl	$0, 40(%rsp)
	leaq	112(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%rax, %rcx
.LEHB65:
	call	_ZN7QObject7connectIM16AnnouncementFeedFvbEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESH_PKNSF_21ContextTypeForFunctorIT0_vE11ContextTypeEOSN_N2Qt14ConnectionTypeE
.LEHE65:
	leaq	104(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QMetaObject10ConnectionD1Ev(%rip), %rax
	call	*%rax
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_D1Ev
	movq	296(%rbp), %rax
	movq	%rax, 192(%rbp)
	movq	352(%rbp), %rax
	movq	%rax, 200(%rbp)
	leaq	80(%rbp), %rax
	leaq	192(%rbp), %rdx
	leaq	16(%rdx), %rcx
	movq	%rax, %rdx
	call	_ZNSt10shared_ptrIbEC1ERKS0_
	movl	$1, %esi
	leaq	64(%rbp), %rax
	leaq	192(%rbp), %rdx
	leaq	32(%rdx), %rcx
	movq	%rax, %rdx
	call	_ZNSt10shared_ptrIbEC1ERKS0_
	movl	$1, %edi
	leaq	16(%rbp), %rax
	leaq	192(%rbp), %rdx
	leaq	48(%rdx), %rcx
	movq	%rax, %rdx
.LEHB66:
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C1ERKS7_
.LEHE66:
	movl	$0, %esi
	movl	$0, %edi
	leaq	192(%rbp), %rdx
	movq	352(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	movl	$3500, %ecx
.LEHB67:
	call	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSD_
.LEHE67:
	leaq	192(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_D1Ev
	movq	296(%rbp), %rax
	movl	$1, %edx
	movq	%rax, %rcx
.LEHB68:
	call	_ZN16AnnouncementFeed7refreshEb
.LEHE68:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_D1Ev
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D1Ev
	leaq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	jmp	.L483
.L477:
	movq	%rax, %rbx
	testb	%r12b, %r12b
	je	.L465
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	jmp	.L465
.L478:
	movq	%rax, %rbx
	testb	%r12b, %r12b
	je	.L468
	leaq	-64(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	jmp	.L468
.L479:
	movq	%rax, %rbx
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_D1Ev
	jmp	.L470
.L482:
	movq	%rax, %rbx
	leaq	192(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_D1Ev
	jmp	.L472
.L481:
	movq	%rax, %rbx
.L472:
	testb	%dil, %dil
	je	.L473
	leaq	192(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
.L473:
	testb	%sil, %sil
	je	.L470
	leaq	192(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	jmp	.L470
.L480:
	movq	%rax, %rbx
.L470:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_D1Ev
.L468:
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_D1Ev
.L465:
	leaq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	jmp	.L475
.L476:
	movq	%rax, %rbx
.L475:
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB69:
	call	_Unwind_Resume
	nop
.LEHE69:
.L483:
	addq	$432, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%r12
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27379:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27379-.LLSDACSB27379
.LLSDACSB27379:
	.uleb128 .LEHB60-.LFB27379
	.uleb128 .LEHE60-.LEHB60
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB61-.LFB27379
	.uleb128 .LEHE61-.LEHB61
	.uleb128 .L476-.LFB27379
	.uleb128 0
	.uleb128 .LEHB62-.LFB27379
	.uleb128 .LEHE62-.LEHB62
	.uleb128 .L477-.LFB27379
	.uleb128 0
	.uleb128 .LEHB63-.LFB27379
	.uleb128 .LEHE63-.LEHB63
	.uleb128 .L478-.LFB27379
	.uleb128 0
	.uleb128 .LEHB64-.LFB27379
	.uleb128 .LEHE64-.LEHB64
	.uleb128 .L480-.LFB27379
	.uleb128 0
	.uleb128 .LEHB65-.LFB27379
	.uleb128 .LEHE65-.LEHB65
	.uleb128 .L479-.LFB27379
	.uleb128 0
	.uleb128 .LEHB66-.LFB27379
	.uleb128 .LEHE66-.LEHB66
	.uleb128 .L481-.LFB27379
	.uleb128 0
	.uleb128 .LEHB67-.LFB27379
	.uleb128 .LEHE67-.LEHB67
	.uleb128 .L482-.LFB27379
	.uleb128 0
	.uleb128 .LEHB68-.LFB27379
	.uleb128 .LEHE68-.LEHB68
	.uleb128 .L480-.LFB27379
	.uleb128 0
	.uleb128 .LEHB69-.LFB27379
	.uleb128 .LEHE69-.LEHB69
	.uleb128 0
	.uleb128 0
.LLSDACSE27379:
	.text
	.seh_endproc
	.align 2
	.def	_ZZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetENKUlvE_clEv
_ZZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetENKUlvE_clEv:
.LFB27425:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	call	_ZN13UpdateChecker8instanceEv
	movq	%rax, %rcx
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movl	$1, %r8d
	movq	%rax, %rdx
	call	_ZN13UpdateChecker15checkForUpdatesEP7QWidgetb
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
.LC15:
	.ascii "auto_check_update\0"
	.text
	.def	_ZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidget;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidget
_ZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidget:
.LFB27424:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
.LEHB70:
	call	_ZN15SettingsManager8instanceEv
.LEHE70:
	movq	%rax, %rbx
	leaq	-64(%rbp), %rax
	movl	$1, %edx
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1Eb(%rip), %rax
	call	*%rax
	leaq	-32(%rbp), %rax
	leaq	.LC15(%rip), %rdx
	movq	%rax, %rcx
.LEHB71:
	call	_ZN7QStringC1EPKc
.LEHE71:
	leaq	-96(%rbp), %rax
	leaq	-64(%rbp), %rcx
	leaq	-32(%rbp), %rdx
	movq	%rcx, %r9
	movq	%rdx, %r8
	movq	%rbx, %rdx
	movq	%rax, %rcx
.LEHB72:
	call	_ZNK15SettingsManager11getPropertyERK7QStringRK8QVariant
.LEHE72:
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZNK8QVariant6toBoolEv(%rip), %rax
.LEHB73:
	call	*%rax
.LEHE73:
	xorl	$1, %eax
	movl	%eax, %ebx
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	testb	%bl, %bl
	jne	.L494
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rax
	movq	%rax, %rdx
	movl	$3000, %ecx
.LEHB74:
	call	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EEvT_OT0_
	jmp	.L485
.L493:
	movq	%rax, %rbx
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	jmp	.L489
.L492:
	movq	%rax, %rbx
.L489:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L490
.L491:
	movq	%rax, %rbx
.L490:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.LEHE74:
.L494:
	nop
.L485:
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27424:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27424-.LLSDACSB27424
.LLSDACSB27424:
	.uleb128 .LEHB70-.LFB27424
	.uleb128 .LEHE70-.LEHB70
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB71-.LFB27424
	.uleb128 .LEHE71-.LEHB71
	.uleb128 .L491-.LFB27424
	.uleb128 0
	.uleb128 .LEHB72-.LFB27424
	.uleb128 .LEHE72-.LEHB72
	.uleb128 .L492-.LFB27424
	.uleb128 0
	.uleb128 .LEHB73-.LFB27424
	.uleb128 .LEHE73-.LEHB73
	.uleb128 .L493-.LFB27424
	.uleb128 0
	.uleb128 .LEHB74-.LFB27424
	.uleb128 .LEHE74-.LEHB74
	.uleb128 0
	.uleb128 0
.LLSDACSE27424:
	.text
	.seh_endproc
	.section .rdata,"dr"
	.align 8
.LC16:
	.ascii "\345\256\211\350\243\205\345\256\236\344\276\213\343\200\201\346\250\241\347\273\204\345\222\214\345\257\274\345\205\245\345\257\274\345\207\272\345\255\230\346\241\243\351\203\275\351\234\200\350\246\201\350\256\277\351\227\256\345\255\230\345\202\250\0"
	.align 8
.LC17:
	.ascii "%1\343\200\202\12\12\346\230\257\345\220\246\345\211\215\345\276\200\347\263\273\347\273\237\350\256\276\347\275\256\346\216\210\346\235\203\357\274\237\346\216\210\346\235\203\345\220\216\350\277\224\345\233\236\345\215\263\345\217\257\347\273\247\347\273\255\344\275\277\347\224\250\343\200\202\0"
	.align 8
.LC18:
	.ascii "\351\234\200\350\246\201\343\200\214\346\211\200\346\234\211\346\226\207\344\273\266\350\256\277\351\227\256\343\200\215\346\235\203\351\231\220\0"
	.align 8
.LC19:
	.ascii "%1\343\200\202\12\12\350\257\267\345\234\250\346\216\245\344\270\213\346\235\245\347\232\204\347\263\273\347\273\237\345\274\271\347\252\227\344\270\255\345\205\201\350\256\270\343\200\202\0"
.LC20:
	.ascii "\351\234\200\350\246\201\345\255\230\345\202\250\346\235\203\351\231\220\0"
	.text
	.def	_ZN12_GLOBAL__N_132requestAndroidStartupPermissionsEP7QWidget;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_132requestAndroidStartupPermissionsEP7QWidget
_ZN12_GLOBAL__N_132requestAndroidStartupPermissionsEP7QWidget:
.LFB27426:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$280, %rsp
	.seh_stackalloc	280
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 176(%rbp)
.LEHB75:
	call	_ZN13AndroidBridge16isAndroidRuntimeEv
	xorl	$1, %eax
	testb	%al, %al
	jne	.L517
	leaq	-80(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC16(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
	call	*%rax
.LEHE75:
.LEHB76:
	call	_ZN13AndroidBridge17hasAllFilesAccessEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L498
	movl	$65536, %edx
	movl	$16384, %ecx
	call	_ZorN13AppMessageBox14StandardButtonES0_
	movl	%eax, %ebx
	leaq	-16(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC17(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
	call	*%rax
.LEHE76:
	leaq	14(%rbp), %rax
	movl	$32, %edx
	movq	%rax, %rcx
	call	_ZN5QCharC1IDsLb1EEET_
	leaq	-48(%rbp), %rax
	leaq	-80(%rbp), %r8
	leaq	-16(%rbp), %rdx
	movzwl	14(%rbp), %ecx
	movw	%cx, 32(%rsp)
	movl	$0, %r9d
	movq	%rax, %rcx
.LEHB77:
	call	_ZNK7QString3argIS_Lb1EEES_RKT_i5QChar
.LEHE77:
	leaq	16(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC18(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
.LEHB78:
	call	*%rax
.LEHE78:
	leaq	-48(%rbp), %rcx
	leaq	16(%rbp), %rdx
	movq	176(%rbp), %rax
	movl	$16384, 32(%rsp)
	movl	%ebx, %r9d
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB79:
	call	_ZN13AppMessageBox8questionEP7QWidgetRK7QStringS4_6QFlagsINS_14StandardButtonEES6_
.LEHE79:
	movl	%eax, 136(%rbp)
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	cmpl	$16384, 136(%rbp)
	jne	.L499
.LEHB80:
	call	_ZN13AndroidBridge20ensureAllFilesAccessEv
.L499:
	movl	$0, %ebx
	jmp	.L500
.L498:
	call	_ZN13AndroidBridge26hasLegacyStoragePermissionEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L501
	movl	$65536, %edx
	movl	$16384, %ecx
	call	_ZorN13AppMessageBox14StandardButtonES0_
	movl	%eax, %ebx
	leaq	80(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC19(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
	call	*%rax
.LEHE80:
	leaq	110(%rbp), %rax
	movl	$32, %edx
	movq	%rax, %rcx
	call	_ZN5QCharC1IDsLb1EEET_
	leaq	48(%rbp), %rax
	leaq	-80(%rbp), %r8
	leaq	80(%rbp), %rdx
	movzwl	110(%rbp), %ecx
	movw	%cx, 32(%rsp)
	movl	$0, %r9d
	movq	%rax, %rcx
.LEHB81:
	call	_ZNK7QString3argIS_Lb1EEES_RKT_i5QChar
.LEHE81:
	leaq	112(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC20(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
.LEHB82:
	call	*%rax
.LEHE82:
	leaq	48(%rbp), %rcx
	leaq	112(%rbp), %rdx
	movq	176(%rbp), %rax
	movl	$16384, 32(%rsp)
	movl	%ebx, %r9d
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB83:
	call	_ZN13AppMessageBox8questionEP7QWidgetRK7QStringS4_6QFlagsINS_14StandardButtonEES6_
.LEHE83:
	movl	%eax, 140(%rbp)
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	cmpl	$16384, 140(%rbp)
	jne	.L501
.LEHB84:
	call	_ZN13AndroidBridge31requestLegacyStoragePermissionsEv
.LEHE84:
.L501:
	movl	$1, %ebx
.L500:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	cmpl	$1, %ebx
	jmp	.L495
.L513:
	movq	%rax, %rbx
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L504
.L512:
	movq	%rax, %rbx
.L504:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L505
.L511:
	movq	%rax, %rbx
.L505:
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L506
.L516:
	movq	%rax, %rbx
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L508
.L515:
	movq	%rax, %rbx
.L508:
	leaq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L509
.L514:
	movq	%rax, %rbx
.L509:
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L506
.L510:
	movq	%rax, %rbx
.L506:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB85:
	call	_Unwind_Resume
.LEHE85:
.L517:
	nop
.L495:
	addq	$280, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27426:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27426-.LLSDACSB27426
.LLSDACSB27426:
	.uleb128 .LEHB75-.LFB27426
	.uleb128 .LEHE75-.LEHB75
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB76-.LFB27426
	.uleb128 .LEHE76-.LEHB76
	.uleb128 .L510-.LFB27426
	.uleb128 0
	.uleb128 .LEHB77-.LFB27426
	.uleb128 .LEHE77-.LEHB77
	.uleb128 .L511-.LFB27426
	.uleb128 0
	.uleb128 .LEHB78-.LFB27426
	.uleb128 .LEHE78-.LEHB78
	.uleb128 .L512-.LFB27426
	.uleb128 0
	.uleb128 .LEHB79-.LFB27426
	.uleb128 .LEHE79-.LEHB79
	.uleb128 .L513-.LFB27426
	.uleb128 0
	.uleb128 .LEHB80-.LFB27426
	.uleb128 .LEHE80-.LEHB80
	.uleb128 .L510-.LFB27426
	.uleb128 0
	.uleb128 .LEHB81-.LFB27426
	.uleb128 .LEHE81-.LEHB81
	.uleb128 .L514-.LFB27426
	.uleb128 0
	.uleb128 .LEHB82-.LFB27426
	.uleb128 .LEHE82-.LEHB82
	.uleb128 .L515-.LFB27426
	.uleb128 0
	.uleb128 .LEHB83-.LFB27426
	.uleb128 .LEHE83-.LEHB83
	.uleb128 .L516-.LFB27426
	.uleb128 0
	.uleb128 .LEHB84-.LFB27426
	.uleb128 .LEHE84-.LEHB84
	.uleb128 .L510-.LFB27426
	.uleb128 0
	.uleb128 .LEHB85-.LFB27426
	.uleb128 .LEHE85-.LEHB85
	.uleb128 0
	.uleb128 0
.LLSDACSE27426:
	.text
	.seh_endproc
	.section .rdata,"dr"
	.align 2
.LC21:
	.ascii "/\0B\0l\0o\0c\0k\0B\0o\0x\0\0\0"
	.text
	.def	_ZN12_GLOBAL__N_120bbTraceDirCandidatesEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_120bbTraceDirCandidatesEv
_ZN12_GLOBAL__N_120bbTraceDirCandidatesEv:
.LFB27427:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$168, %rsp
	.seh_stackalloc	168
	leaq	160(%rsp), %rbp
	.seh_setframe	%rbp, 160
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	leaq	-64(%rbp), %rax
	leaq	.LC21(%rip), %rdx
	movq	%rdx, -8(%rbp)
	movq	-8(%rbp), %rdx
	movl	$9, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	-64(%rbp), %rdx
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	-32(%rbp), %rax
	movl	$7, %edx
	movq	%rax, %rcx
	movq	__imp__ZN14QStandardPaths16writableLocationENS_16StandardLocationE(%rip), %rax
.LEHB86:
	call	*%rax
.LEHE86:
	leaq	-128(%rbp), %rax
	leaq	-96(%rbp), %rcx
	leaq	-32(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB87:
	call	_ZplO7QStringRKS_
.LEHE87:
	leaq	-128(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
.LEHB88:
	call	_ZN5QListI7QStringEC1IS0_vEERKT_
.LEHE88:
	nop
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	jmp	.L527
.L526:
	movq	%rax, %rbx
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L522
.L525:
	movq	%rax, %rbx
.L522:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L523
.L524:
	movq	%rax, %rbx
.L523:
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB89:
	call	_Unwind_Resume
.LEHE89:
.L527:
	movq	32(%rbp), %rax
	addq	$168, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27427:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27427-.LLSDACSB27427
.LLSDACSB27427:
	.uleb128 .LEHB86-.LFB27427
	.uleb128 .LEHE86-.LEHB86
	.uleb128 .L524-.LFB27427
	.uleb128 0
	.uleb128 .LEHB87-.LFB27427
	.uleb128 .LEHE87-.LEHB87
	.uleb128 .L525-.LFB27427
	.uleb128 0
	.uleb128 .LEHB88-.LFB27427
	.uleb128 .LEHE88-.LEHB88
	.uleb128 .L526-.LFB27427
	.uleb128 0
	.uleb128 .LEHB89-.LFB27427
	.uleb128 .LEHE89-.LEHB89
	.uleb128 0
	.uleb128 0
.LLSDACSE27427:
	.text
	.seh_endproc
	.section .rdata,"dr"
	.align 2
.LC22:
	.ascii "/\0.\0w\0r\0i\0t\0e\0_\0p\0r\0o\0b\0e\0\0\0"
	.text
	.align 2
	.def	_ZZN12_GLOBAL__N_110bbTraceDirEvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_110bbTraceDirEvENKUlvE_clEv
_ZZN12_GLOBAL__N_110bbTraceDirEvENKUlvE_clEv:
.LFB27429:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$256, %rsp
	.seh_stackalloc	256
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 160(%rbp)
	movq	%rdx, 168(%rbp)
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
.LEHB90:
	call	_ZN12_GLOBAL__N_120bbTraceDirCandidatesEv
.LEHE90:
	leaq	-64(%rbp), %rax
	movq	%rax, 120(%rbp)
	movq	120(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE5beginEv
	movq	%rax, -72(%rbp)
	movq	120(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE3endEv
	movq	%rax, -80(%rbp)
	jmp	.L529
.L537:
	leaq	-72(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratordeEv
	movq	%rax, 112(%rbp)
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1Ev
	leaq	-32(%rbp), %rdx
	leaq	-40(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN4QDirC1ERK7QString(%rip), %rax
.LEHB91:
	call	*%rax
.LEHE91:
	leaq	-8(%rbp), %rax
	movl	%esi, %edx
	movq	%rax, %rcx
	call	_ZNSt8optionalI6QFlagsIN11QFileDevice10PermissionEEEC1ESt9nullopt_t
	movq	-8(%rbp), %rcx
	movq	112(%rbp), %rdx
	leaq	-40(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	movq	__imp__ZNK4QDir6mkpathERK7QStringSt8optionalI6QFlagsIN11QFileDevice10PermissionEEE(%rip), %rax
.LEHB92:
	call	*%rax
.LEHE92:
	xorl	$1, %eax
	movl	%eax, %ebx
	leaq	-40(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN4QDirD1Ev(%rip), %rax
	call	*%rax
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	testb	%bl, %bl
	jne	.L551
	leaq	64(%rbp), %rax
	leaq	.LC22(%rip), %rdx
	movq	%rdx, 104(%rbp)
	movq	104(%rbp), %rdx
	movl	$13, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	64(%rbp), %rdx
	leaq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	movq	%rbp, %rax
	leaq	32(%rbp), %rcx
	movq	112(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB93:
	call	_ZplRK7QStringS1_
.LEHE93:
	movq	%rbp, %rdx
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFileC1ERK7QString(%rip), %rax
.LEHB94:
	call	*%rax
.LEHE94:
	movq	%rbp, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	100(%rbp), %rax
	movl	$2, %edx
	movq	%rax, %rcx
	call	_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEC1ES1_
	movl	100(%rbp), %edx
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFile4openE6QFlagsIN13QIODeviceBase12OpenModeFlagEE(%rip), %rax
.LEHB95:
	call	*%rax
	testb	%al, %al
	je	.L533
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QFileDevice5closeEv(%rip), %rax
	call	*%rax
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFile6removeEv(%rip), %rax
	call	*%rax
.LEHE95:
	movq	112(%rbp), %rdx
	movq	160(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movl	$0, %ebx
	jmp	.L534
.L533:
	movl	$1, %ebx
.L534:
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFileD1Ev(%rip), %rax
	call	*%rax
	cmpl	$1, %ebx
	jne	.L536
	jmp	.L531
.L551:
	nop
.L531:
	leaq	-72(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE14const_iteratorppEv
.L529:
	movq	-80(%rbp), %rdx
	leaq	-72(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratorneES2_
	testb	%al, %al
	jne	.L537
	movq	160(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1Ev
.L536:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	jmp	.L550
.L546:
	movq	%rax, %rbx
	leaq	-40(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN4QDirD1Ev(%rip), %rax
	call	*%rax
	jmp	.L540
.L545:
	movq	%rax, %rbx
.L540:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L541
.L548:
	movq	%rax, %rbx
	movq	%rbp, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L543
.L547:
	movq	%rax, %rbx
.L543:
	leaq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	jmp	.L541
.L549:
	movq	%rax, %rbx
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFileD1Ev(%rip), %rax
	call	*%rax
.L541:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB96:
	call	_Unwind_Resume
.LEHE96:
.L550:
	movq	160(%rbp), %rax
	addq	$256, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27429:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27429-.LLSDACSB27429
.LLSDACSB27429:
	.uleb128 .LEHB90-.LFB27429
	.uleb128 .LEHE90-.LEHB90
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB91-.LFB27429
	.uleb128 .LEHE91-.LEHB91
	.uleb128 .L545-.LFB27429
	.uleb128 0
	.uleb128 .LEHB92-.LFB27429
	.uleb128 .LEHE92-.LEHB92
	.uleb128 .L546-.LFB27429
	.uleb128 0
	.uleb128 .LEHB93-.LFB27429
	.uleb128 .LEHE93-.LEHB93
	.uleb128 .L547-.LFB27429
	.uleb128 0
	.uleb128 .LEHB94-.LFB27429
	.uleb128 .LEHE94-.LEHB94
	.uleb128 .L548-.LFB27429
	.uleb128 0
	.uleb128 .LEHB95-.LFB27429
	.uleb128 .LEHE95-.LEHB95
	.uleb128 .L549-.LFB27429
	.uleb128 0
	.uleb128 .LEHB96-.LFB27429
	.uleb128 .LEHE96-.LEHB96
	.uleb128 0
	.uleb128 0
.LLSDACSE27429:
	.text
	.seh_endproc
.lcomm _ZZN12_GLOBAL__N_110bbTraceDirEvE3dir,24,16
.lcomm _ZGVZN12_GLOBAL__N_110bbTraceDirEvE3dir,8,8
	.def	__tcf_0;	.scl	3;	.type	32;	.endef
	.seh_proc	__tcf_0
__tcf_0:
.LFB27432:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	leaq	_ZZN12_GLOBAL__N_110bbTraceDirEvE3dir(%rip), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN12_GLOBAL__N_110bbTraceDirEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_110bbTraceDirEv
_ZN12_GLOBAL__N_110bbTraceDirEv:
.LFB27428:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$48, %rsp
	.seh_stackalloc	48
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movzbl	_ZGVZN12_GLOBAL__N_110bbTraceDirEvE3dir(%rip), %eax
	testb	%al, %al
	sete	%al
	testb	%al, %al
	je	.L554
	leaq	_ZGVZN12_GLOBAL__N_110bbTraceDirEvE3dir(%rip), %rax
	movq	%rax, %rcx
	call	__cxa_guard_acquire
	testl	%eax, %eax
	setne	%al
	testb	%al, %al
	je	.L554
	movl	$0, %esi
	leaq	_ZZN12_GLOBAL__N_110bbTraceDirEvE3dir(%rip), %rcx
	leaq	-1(%rbp), %rax
	movq	%rax, %rdx
.LEHB97:
	call	_ZZN12_GLOBAL__N_110bbTraceDirEvENKUlvE_clEv
.LEHE97:
	leaq	__tcf_0(%rip), %rax
	movq	%rax, %rcx
	call	atexit
	leaq	_ZGVZN12_GLOBAL__N_110bbTraceDirEvE3dir(%rip), %rax
	movq	%rax, %rcx
	call	__cxa_guard_release
.L554:
	movq	32(%rbp), %rax
	leaq	_ZZN12_GLOBAL__N_110bbTraceDirEvE3dir(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	jmp	.L559
.L558:
	movq	%rax, %rbx
	testb	%sil, %sil
	jne	.L557
	leaq	_ZGVZN12_GLOBAL__N_110bbTraceDirEvE3dir(%rip), %rax
	movq	%rax, %rcx
	call	__cxa_guard_abort
.L557:
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB98:
	call	_Unwind_Resume
.LEHE98:
.L559:
	movq	32(%rbp), %rax
	addq	$48, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27428:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27428-.LLSDACSB27428
.LLSDACSB27428:
	.uleb128 .LEHB97-.LFB27428
	.uleb128 .LEHE97-.LEHB97
	.uleb128 .L558-.LFB27428
	.uleb128 0
	.uleb128 .LEHB98-.LFB27428
	.uleb128 .LEHE98-.LEHB98
	.uleb128 0
	.uleb128 0
.LLSDACSE27428:
	.text
	.seh_endproc
.lcomm _ZZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir,24,16
.lcomm _ZGVZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir,8,8
	.def	__tcf_1;	.scl	3;	.type	32;	.endef
	.seh_proc	__tcf_1
__tcf_1:
.LFB27434:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	leaq	_ZZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir(%rip), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
.lcomm _ZZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE10loggedPath,1,1
	.section	.text$_ZN9QtPrivate19QFlagsStorageHelperIN13QIODeviceBase12OpenModeFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate19QFlagsStorageHelperIN13QIODeviceBase12OpenModeFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
	.def	_ZN9QtPrivate19QFlagsStorageHelperIN13QIODeviceBase12OpenModeFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate19QFlagsStorageHelperIN13QIODeviceBase12OpenModeFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
_ZN9QtPrivate19QFlagsStorageHelperIN13QIODeviceBase12OpenModeFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj:
.LFB27437:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate13QFlagsStorageIN13QIODeviceBase12OpenModeFlagEEC2ESt10in_place_tj
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEC1ES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEC1ES1_
	.def	_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEC1ES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEC1ES1_
_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEC1ES1_:
.LFB27440:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QFlagsStorageHelperIN13QIODeviceBase12OpenModeFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate13QFlagsStorageIN13QIODeviceBase12OpenModeFlagEEC2ESt10in_place_tj,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate13QFlagsStorageIN13QIODeviceBase12OpenModeFlagEEC2ESt10in_place_tj
	.def	_ZN9QtPrivate13QFlagsStorageIN13QIODeviceBase12OpenModeFlagEEC2ESt10in_place_tj;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate13QFlagsStorageIN13QIODeviceBase12OpenModeFlagEEC2ESt10in_place_tj
_ZN9QtPrivate13QFlagsStorageIN13QIODeviceBase12OpenModeFlagEEC2ESt10in_place_tj:
.LFB27442:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
	.align 8
.LC23:
	.ascii "[Trace] \346\262\241\346\234\211\345\217\257\345\206\231\347\232\204\345\220\257\345\212\250\350\275\250\350\277\271\347\233\256\345\275\225\0"
	.align 8
.LC24:
	.ascii "/\0B\0l\0o\0c\0k\0B\0o\0x\0/T\250R\345e\327_.\0t\0x\0t\0\0\0"
	.align 8
.LC25:
	.ascii "y\0y\0y\0y\0-\0M\0M\0-\0d\0d\0 \0H\0H\0:\0m\0m\0:\0s\0s\0.\0z\0z\0z\0\0\0"
	.align 2
.LC26:
	.ascii " \0 \0\0\0"
	.text
	.def	_ZN12_GLOBAL__N_114bbStartupTraceERK7QStringb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN12_GLOBAL__N_114bbStartupTraceERK7QStringb
_ZN12_GLOBAL__N_114bbStartupTraceERK7QStringb:
.LFB27433:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$400, %rsp
	.seh_stackalloc	400
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 304(%rbp)
	movl	%edx, %eax
	movb	%al, 312(%rbp)
	movzbl	_ZGVZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir(%rip), %eax
	testb	%al, %al
	sete	%al
	testb	%al, %al
	je	.L565
	leaq	_ZGVZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir(%rip), %rax
	movq	%rax, %rcx
	call	__cxa_guard_acquire
	testl	%eax, %eax
	setne	%al
	testb	%al, %al
	je	.L565
	movl	$0, %esi
	leaq	_ZZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir(%rip), %rax
	movq	%rax, %rcx
.LEHB99:
	call	_ZN12_GLOBAL__N_110bbTraceDirEv
.LEHE99:
	leaq	__tcf_1(%rip), %rax
	movq	%rax, %rcx
	call	atexit
	leaq	_ZGVZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir(%rip), %rax
	movq	%rax, %rcx
	call	__cxa_guard_release
.L565:
	leaq	_ZZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir(%rip), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	testb	%al, %al
	je	.L566
	movzbl	_ZZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE10loggedPath(%rip), %eax
	xorl	$1, %eax
	testb	%al, %al
	je	.L567
	leaq	-16(%rbp), %rax
	movl	$0, %r9d
	movl	$0, %r8d
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN14QMessageLoggerC1EPKciS1_
	leaq	-24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK14QMessageLogger7warningEv(%rip), %rax
.LEHB100:
	call	*%rax
.LEHE100:
	leaq	-24(%rbp), %rax
	leaq	.LC23(%rip), %rdx
	movq	%rax, %rcx
.LEHB101:
	call	_ZN6QDebuglsEPKc
.LEHE101:
	leaq	-24(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
.L567:
	movb	$1, _ZZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE10loggedPath(%rip)
	jmp	.L564
.L566:
	leaq	48(%rbp), %rax
	leaq	.LC24(%rip), %rdx
	movq	%rdx, 264(%rbp)
	movq	264(%rbp), %rdx
	movl	$17, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	48(%rbp), %rdx
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	-48(%rbp), %rax
	leaq	16(%rbp), %rdx
	movq	%rdx, %r8
	leaq	_ZZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir(%rip), %rdx
	movq	%rax, %rcx
.LEHB102:
	call	_ZplRK7QStringS1_
.LEHE102:
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	-48(%rbp), %rdx
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFileC1ERK7QString(%rip), %rax
.LEHB103:
	call	*%rax
.LEHE103:
	movl	$2, -68(%rbp)
	cmpb	$0, 312(%rbp)
	je	.L570
	movl	$8, %edx
	jmp	.L571
.L570:
	movl	$4, %edx
.L571:
	leaq	-68(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEoRES1_
	movl	-68(%rbp), %edx
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFile4openE6QFlagsIN13QIODeviceBase12OpenModeFlagEE(%rip), %rax
.LEHB104:
	call	*%rax
	xorl	$1, %eax
	testb	%al, %al
	je	.L572
	movl	$0, %ebx
	jmp	.L573
.L572:
	movb	$1, _ZZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE10loggedPath(%rip)
	leaq	-64(%rbp), %rdx
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QTextStreamC1EP9QIODevice(%rip), %rax
	call	*%rax
.LEHE104:
	leaq	104(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QDateTime15currentDateTimeEv(%rip), %rax
.LEHB105:
	call	*%rax
.LEHE105:
	leaq	144(%rbp), %rax
	leaq	.LC25(%rip), %rdx
	movq	%rdx, 256(%rbp)
	movq	256(%rbp), %rdx
	movl	$23, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	144(%rbp), %rdx
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	80(%rbp), %rax
	leaq	112(%rbp), %rcx
	leaq	104(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
	movq	__imp__ZNK9QDateTime8toStringERK7QString(%rip), %rax
.LEHB106:
	call	*%rax
.LEHE106:
	leaq	80(%rbp), %rdx
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QTextStreamlsERK7QString(%rip), %rax
.LEHB107:
	call	*%rax
.LEHE107:
	movq	%rax, %rbx
	leaq	208(%rbp), %rax
	leaq	.LC26(%rip), %rdx
	movq	%rdx, 248(%rbp)
	movq	248(%rbp), %rdx
	movl	$2, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	208(%rbp), %rdx
	leaq	176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	176(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZN11QTextStreamlsERK7QString(%rip), %rax
.LEHB108:
	call	*%rax
	movq	%rax, %rcx
	movq	304(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZN11QTextStreamlsERK7QString(%rip), %rax
	call	*%rax
	movq	%rax, %rbx
	leaq	247(%rbp), %rax
	movl	$10, %edx
	movq	%rax, %rcx
	call	_ZN11QLatin1CharC1Ec
	movzbl	247(%rbp), %edx
	leaq	244(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QCharC1I11QLatin1CharLb1EEET_
	movzwl	244(%rbp), %eax
	movl	%eax, %edx
	movq	%rbx, %rcx
	movq	__imp__ZN11QTextStreamlsE5QChar(%rip), %rax
	call	*%rax
.LEHE108:
	leaq	176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	208(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	144(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	104(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QDateTimeD1Ev(%rip), %rax
	call	*%rax
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QTextStreamD1Ev(%rip), %rax
	call	*%rax
	movl	$1, %ebx
.L573:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFileD1Ev(%rip), %rax
	call	*%rax
	cmpl	$1, %ebx
	jne	.L576
	movl	$1, %ebx
	jmp	.L577
.L576:
	movl	$0, %ebx
.L577:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	cmpl	$1, %ebx
	jmp	.L564
.L589:
	movq	%rax, %rbx
	testb	%sil, %sil
	jne	.L580
	leaq	_ZGVZN12_GLOBAL__N_114bbStartupTraceERK7QStringbE3dir(%rip), %rax
	movq	%rax, %rcx
	call	__cxa_guard_abort
.L580:
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB109:
	call	_Unwind_Resume
.L590:
	movq	%rax, %rbx
	leaq	-24(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L591:
	movq	%rax, %rbx
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L597:
	movq	%rax, %rbx
	leaq	176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	208(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	jmp	.L584
.L596:
	movq	%rax, %rbx
.L584:
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L585
.L595:
	movq	%rax, %rbx
.L585:
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	144(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	104(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QDateTimeD1Ev(%rip), %rax
	call	*%rax
	jmp	.L586
.L594:
	movq	%rax, %rbx
.L586:
	leaq	-96(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QTextStreamD1Ev(%rip), %rax
	call	*%rax
	jmp	.L587
.L593:
	movq	%rax, %rbx
.L587:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFileD1Ev(%rip), %rax
	call	*%rax
	jmp	.L588
.L592:
	movq	%rax, %rbx
.L588:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
	nop
.LEHE109:
.L564:
	addq	$400, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27433:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27433-.LLSDACSB27433
.LLSDACSB27433:
	.uleb128 .LEHB99-.LFB27433
	.uleb128 .LEHE99-.LEHB99
	.uleb128 .L589-.LFB27433
	.uleb128 0
	.uleb128 .LEHB100-.LFB27433
	.uleb128 .LEHE100-.LEHB100
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB101-.LFB27433
	.uleb128 .LEHE101-.LEHB101
	.uleb128 .L590-.LFB27433
	.uleb128 0
	.uleb128 .LEHB102-.LFB27433
	.uleb128 .LEHE102-.LEHB102
	.uleb128 .L591-.LFB27433
	.uleb128 0
	.uleb128 .LEHB103-.LFB27433
	.uleb128 .LEHE103-.LEHB103
	.uleb128 .L592-.LFB27433
	.uleb128 0
	.uleb128 .LEHB104-.LFB27433
	.uleb128 .LEHE104-.LEHB104
	.uleb128 .L593-.LFB27433
	.uleb128 0
	.uleb128 .LEHB105-.LFB27433
	.uleb128 .LEHE105-.LEHB105
	.uleb128 .L594-.LFB27433
	.uleb128 0
	.uleb128 .LEHB106-.LFB27433
	.uleb128 .LEHE106-.LEHB106
	.uleb128 .L595-.LFB27433
	.uleb128 0
	.uleb128 .LEHB107-.LFB27433
	.uleb128 .LEHE107-.LEHB107
	.uleb128 .L596-.LFB27433
	.uleb128 0
	.uleb128 .LEHB108-.LFB27433
	.uleb128 .LEHE108-.LEHB108
	.uleb128 .L597-.LFB27433
	.uleb128 0
	.uleb128 .LEHB109-.LFB27433
	.uleb128 .LEHE109-.LEHB109
	.uleb128 0
	.uleb128 0
.LLSDACSE27433:
	.text
	.seh_endproc
	.section .rdata,"dr"
.LC27:
	.ascii "\351\200\200\345\207\272\344\270\255\0"
	.text
	.align 2
	.def	_ZZ4mainENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZ4mainENKUlvE_clEv
_ZZ4mainENKUlvE_clEv:
.LFB27445:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$88, %rsp
	.seh_stackalloc	88
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, 32(%rbp)
.LEHB110:
	call	_ZN13CrashReporter8instanceEv
	movq	%rax, %rbx
	leaq	-32(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC27(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
	call	*%rax
.LEHE110:
	leaq	-32(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB111:
	call	_ZN13CrashReporter11setAppPhaseERK7QString
.LEHE111:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.LEHB112:
	call	_ZN9Telemetry8instanceEv
	movq	%rax, %rcx
	call	_ZN9Telemetry8shutdownEv
	call	_ZN13CrashReporter8instanceEv
	movq	%rax, %rcx
	call	_ZN13CrashReporter8shutdownEv
	call	_ZN14LauncherLogger8shutdownEv
	jmp	.L601
.L600:
	movq	%rax, %rbx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
	nop
.LEHE112:
.L601:
	addq	$88, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27445:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27445-.LLSDACSB27445
.LLSDACSB27445:
	.uleb128 .LEHB110-.LFB27445
	.uleb128 .LEHE110-.LEHB110
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB111-.LFB27445
	.uleb128 .LEHE111-.LEHB111
	.uleb128 .L600-.LFB27445
	.uleb128 0
	.uleb128 .LEHB112-.LFB27445
	.uleb128 .LEHE112-.LEHB112
	.uleb128 0
	.uleb128 0
.LLSDACSE27445:
	.text
	.seh_endproc
	.section .rdata,"dr"
.LC28:
	.ascii "joinBuffer\0"
	.text
	.align 2
	.def	_ZZZ4mainENKUlvE0_clEvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZ4mainENKUlvE0_clEvENKUlvE_clEv
_ZZZ4mainENKUlvE0_clEvENKUlvE_clEv:
.LFB27449:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$424, %rsp
	.seh_stackalloc	424
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 320(%rbp)
	movq	320(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rdx
	leaq	48(%rbp), %rax
	leaq	.LC28(%rip), %r8
	movq	%rax, %rcx
	movq	__imp__ZNK7QObject8propertyEPKc(%rip), %rax
.LEHB113:
	call	*%rax
.LEHE113:
	leaq	16(%rbp), %rax
	leaq	48(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK8QVariant11toByteArrayEv(%rip), %rax
.LEHB114:
	call	*%rax
.LEHE114:
	leaq	48(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	320(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rdx
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QIODevice7readAllEv(%rip), %rax
.LEHB115:
	call	*%rax
.LEHE115:
	leaq	80(%rbp), %rdx
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
.LEHB116:
	call	_ZN10QByteArraypLERKS_
.LEHE116:
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	leaq	16(%rbp), %rax
	movl	$10, %edx
	movq	%rax, %rcx
	call	_ZNK10QByteArray8containsEc
	xorl	$1, %eax
	testb	%al, %al
	je	.L603
	movq	320(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rbx
	leaq	16(%rbp), %rdx
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1ERK10QByteArray(%rip), %rax
	call	*%rax
	leaq	112(%rbp), %rax
	movq	%rax, %r8
	leaq	.LC28(%rip), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB117:
	call	_ZN7QObject11setPropertyEPKcO8QVariant
.LEHE117:
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movl	$0, %ebx
	jmp	.L604
.L603:
	movq	320(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rbx
	leaq	176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayC1Ev
	leaq	176(%rbp), %rdx
	leaq	144(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1ERK10QByteArray(%rip), %rax
	call	*%rax
	leaq	144(%rbp), %rax
	movq	%rax, %r8
	leaq	.LC28(%rip), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB118:
	call	_ZN7QObject11setPropertyEPKcO8QVariant
.LEHE118:
	leaq	144(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	leaq	176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	leaq	16(%rbp), %rax
	movl	$0, %r8d
	movl	$10, %edx
	movq	%rax, %rcx
	call	_ZNK10QByteArray7indexOfEcx
	movq	%rax, %rcx
	leaq	240(%rbp), %rax
	leaq	16(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB119:
	call	_ZNKR10QByteArray4leftEx
.LEHE119:
	leaq	208(%rbp), %rax
	leaq	240(%rbp), %rdx
	movq	%rax, %rcx
.LEHB120:
	call	_ZNO10QByteArray7trimmedEv
.LEHE120:
	leaq	-16(%rbp), %rax
	leaq	208(%rbp), %rdx
	movq	%rax, %rcx
.LEHB121:
	call	_ZN7QString8fromUtf8IvEES_RK10QByteArray
.LEHE121:
	leaq	208(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	leaq	240(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	testb	%al, %al
	je	.L605
	movl	$0, %ebx
	jmp	.L606
.L605:
	movq	320(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
.LEHB122:
	call	_ZN10MainWindow12showFromTrayEv
	leaq	272(%rbp), %rax
	leaq	_ZN12_GLOBAL__N_1L22kQuickLaunchFilePrefixE(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1ILy15EEERAT__Kc
	leaq	-48(%rbp), %rcx
	movq	272(%rbp), %rax
	movq	280(%rbp), %rdx
	movq	%rax, -96(%rbp)
	movq	%rdx, -88(%rbp)
	leaq	-96(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZN7QString10fromLatin1E14QByteArrayView(%rip), %rax
	call	*%rax
.LEHE122:
	leaq	-48(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movl	$1, %r8d
	movq	%rax, %rcx
	movq	__imp__ZNK7QString10startsWithERKS_N2Qt15CaseSensitivityE(%rip), %rax
.LEHB123:
	call	*%rax
	testb	%al, %al
	je	.L607
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString4sizeEv
	movq	%rax, %rcx
	leaq	-80(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	$-1, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
	movq	__imp__ZNKR7QString3midExx(%rip), %rax
	call	*%rax
.LEHE123:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L608
	movq	320(%rbp), %rax
	movq	(%rax), %rax
	leaq	-80(%rbp), %rdx
	movq	%rax, %rcx
.LEHB124:
	call	_ZN10MainWindow29handleExternalQuickLaunchFileERK7QString
.LEHE124:
.L608:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L609
.L607:
	movq	320(%rbp), %rax
	movq	(%rax), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
.LEHB125:
	call	_ZN10MainWindow21handleExternalJoinUrlERK7QString
.LEHE125:
.L609:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movl	$1, %ebx
.L606:
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	cmpl	$1, %ebx
	jne	.L610
	movl	$1, %ebx
	jmp	.L604
.L610:
	movl	$0, %ebx
.L604:
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	cmpl	$1, %ebx
	jmp	.L633
.L623:
	movq	%rax, %rbx
	leaq	48(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB126:
	call	_Unwind_Resume
.L624:
	movq	%rax, %rbx
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	jmp	.L615
.L626:
	movq	%rax, %rbx
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	jmp	.L615
.L627:
	movq	%rax, %rbx
	leaq	144(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	leaq	176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	jmp	.L615
.L629:
	movq	%rax, %rbx
	leaq	208(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	jmp	.L619
.L628:
	movq	%rax, %rbx
.L619:
	leaq	240(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	jmp	.L615
.L632:
	movq	%rax, %rbx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L621
.L631:
	movq	%rax, %rbx
.L621:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L622
.L630:
	movq	%rax, %rbx
.L622:
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L615
.L625:
	movq	%rax, %rbx
.L615:
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QByteArrayD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
	nop
.LEHE126:
.L633:
	addq	$424, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27449:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27449-.LLSDACSB27449
.LLSDACSB27449:
	.uleb128 .LEHB113-.LFB27449
	.uleb128 .LEHE113-.LEHB113
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB114-.LFB27449
	.uleb128 .LEHE114-.LEHB114
	.uleb128 .L623-.LFB27449
	.uleb128 0
	.uleb128 .LEHB115-.LFB27449
	.uleb128 .LEHE115-.LEHB115
	.uleb128 .L625-.LFB27449
	.uleb128 0
	.uleb128 .LEHB116-.LFB27449
	.uleb128 .LEHE116-.LEHB116
	.uleb128 .L624-.LFB27449
	.uleb128 0
	.uleb128 .LEHB117-.LFB27449
	.uleb128 .LEHE117-.LEHB117
	.uleb128 .L626-.LFB27449
	.uleb128 0
	.uleb128 .LEHB118-.LFB27449
	.uleb128 .LEHE118-.LEHB118
	.uleb128 .L627-.LFB27449
	.uleb128 0
	.uleb128 .LEHB119-.LFB27449
	.uleb128 .LEHE119-.LEHB119
	.uleb128 .L625-.LFB27449
	.uleb128 0
	.uleb128 .LEHB120-.LFB27449
	.uleb128 .LEHE120-.LEHB120
	.uleb128 .L628-.LFB27449
	.uleb128 0
	.uleb128 .LEHB121-.LFB27449
	.uleb128 .LEHE121-.LEHB121
	.uleb128 .L629-.LFB27449
	.uleb128 0
	.uleb128 .LEHB122-.LFB27449
	.uleb128 .LEHE122-.LEHB122
	.uleb128 .L630-.LFB27449
	.uleb128 0
	.uleb128 .LEHB123-.LFB27449
	.uleb128 .LEHE123-.LEHB123
	.uleb128 .L631-.LFB27449
	.uleb128 0
	.uleb128 .LEHB124-.LFB27449
	.uleb128 .LEHE124-.LEHB124
	.uleb128 .L632-.LFB27449
	.uleb128 0
	.uleb128 .LEHB125-.LFB27449
	.uleb128 .LEHE125-.LEHB125
	.uleb128 .L631-.LFB27449
	.uleb128 0
	.uleb128 .LEHB126-.LFB27449
	.uleb128 .LEHE126-.LEHB126
	.uleb128 0
	.uleb128 0
.LLSDACSE27449:
	.text
	.seh_endproc
	.align 2
	.def	_ZZ4mainENKUlvE0_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZ4mainENKUlvE0_clEv
_ZZ4mainENKUlvE0_clEv:
.LFB27448:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%r15
	.seh_pushreg	%r15
	pushq	%r14
	.seh_pushreg	%r14
	pushq	%r13
	.seh_pushreg	%r13
	pushq	%r12
	.seh_pushreg	%r12
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	subq	$144, %rsp
	.seh_stackalloc	144
	leaq	144(%rsp), %rbp
	.seh_setframe	%rbp, 144
	.seh_endprologue
	movq	%rcx, 64(%rbp)
.L636:
	movq	64(%rbp), %rax
	movq	8(%rax), %rax
	movq	(%rax), %rax
	addq	$104, %rax
	movq	(%rax), %rdx
	movq	64(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	*%rdx
	movq	%rax, -8(%rbp)
	cmpq	$0, -8(%rbp)
	je	.L637
	movq	__imp__ZN7QObject11deleteLaterEv(%rip), %r14
	movl	$0, %r15d
	movq	%r14, -64(%rbp)
	movq	%r15, -56(%rbp)
	movq	__imp__ZN12QLocalSocket12disconnectedEv(%rip), %r12
	movl	$0, %r13d
	leaq	-72(%rbp), %rax
	movq	%r12, -96(%rbp)
	movq	%r13, -88(%rbp)
	movq	-8(%rbp), %r9
	leaq	-96(%rbp), %r8
	movq	-8(%rbp), %rdx
	movl	$0, 40(%rsp)
	leaq	-64(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%rax, %rcx
	call	_ZN7QObject7connectIM12QLocalSocketFvvEMS_FvvEEEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE
	leaq	-72(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QMetaObject10ConnectionD1Ev(%rip), %rax
	call	*%rax
	movq	64(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -32(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, -24(%rbp)
	movq	__imp__ZN9QIODevice9readyReadEv(%rip), %rsi
	movl	$0, %edi
	leaq	-40(%rbp), %rax
	movq	%rsi, -96(%rbp)
	movq	%rdi, -88(%rbp)
	leaq	-32(%rbp), %r8
	leaq	-96(%rbp), %rcx
	movq	-8(%rbp), %rdx
	movq	%r8, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN7QObject7connectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_OT0_
	leaq	-40(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QMetaObject10ConnectionD1Ev(%rip), %rax
	call	*%rax
	jmp	.L636
.L637:
	nop
	addq	$144, %rsp
	popq	%rsi
	popq	%rdi
	popq	%r12
	popq	%r13
	popq	%r14
	popq	%r15
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN16AsyncInitializerD1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN16AsyncInitializerD1Ev
	.def	_ZN16AsyncInitializerD1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN16AsyncInitializerD1Ev
_ZN16AsyncInitializerD1Ev:
.LFB27452:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	.refptr._ZTV16AsyncInitializer(%rip), %rax
	leaq	16(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN7QObjectD2Ev(%rip), %rax
	call	*%rax
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENKUlvE_clEv
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENKUlvE_clEv:
.LFB27457:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	16(%rbp), %rdx
	addq	$8, %rdx
	movq	%rax, %rcx
	call	_ZN10MainWindow21handleExternalJoinUrlERK7QString
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_D2Ev
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_D2Ev:
.LFB27459:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_D1Ev,_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_D2Ev
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_PKcESt26is_member_function_pointerIS4_EEE:
	.space 1
	.text
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENKUlvE0_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENKUlvE0_clEv
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENKUlvE0_clEv:
.LFB27461:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN10MainWindow12showFromTrayEv
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	16(%rbp), %rdx
	addq	$8, %rdx
	movq	%rax, %rcx
	call	_ZN10MainWindow29handleExternalQuickLaunchFileERK7QString
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_D2Ev
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_D2Ev:
.LFB27463:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_D1Ev,_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_D2Ev
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_PKcESt26is_member_function_pointerIS4_EEE:
	.space 1
	.text
	.align 2
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEv
_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEv:
.LFB27456:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$104, %rsp
	.seh_stackalloc	104
	leaq	96(%rsp), %rbp
	.seh_setframe	%rbp, 96
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L644
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -64(%rbp)
	movq	32(%rbp), %rax
	leaq	8(%rax), %rdx
	leaq	-64(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rdx
	leaq	-64(%rbp), %rax
	movq	%rax, %r8
	movl	$600, %ecx
.LEHB127:
	call	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_
.LEHE127:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_D1Ev
.L644:
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L650
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -32(%rbp)
	movq	32(%rbp), %rax
	leaq	32(%rax), %rdx
	leaq	-32(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %r8
	movl	$900, %ecx
.LEHB128:
	call	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_
.LEHE128:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_D1Ev
	jmp	.L650
.L648:
	movq	%rax, %rbx
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_D1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB129:
	call	_Unwind_Resume
.L649:
	movq	%rax, %rbx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_D1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.LEHE129:
.L650:
	nop
	addq	$104, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27456:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27456-.LLSDACSB27456
.LLSDACSB27456:
	.uleb128 .LEHB127-.LFB27456
	.uleb128 .LEHE127-.LEHB127
	.uleb128 .L648-.LFB27456
	.uleb128 0
	.uleb128 .LEHB128-.LFB27456
	.uleb128 .LEHE128-.LEHB128
	.uleb128 .L649-.LFB27456
	.uleb128 0
	.uleb128 .LEHB129-.LFB27456
	.uleb128 .LEHE129-.LEHB129
	.uleb128 0
	.uleb128 0
.LLSDACSE27456:
	.text
	.seh_endproc
	.align 2
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D2Ev
_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D2Ev:
.LFB27466:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D1Ev,_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D2Ev
	.align 2
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlSt8functionIFvvEEE_clES3_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlSt8functionIFvvEEE_clES3_
_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlSt8functionIFvvEEE_clES3_:
.LFB27468:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
.LEHB130:
	call	_ZN13CrashReporter8instanceEv
.LEHE130:
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRSt8functionIFvvEEEONSt16remove_referenceIT_E4typeEOS5_
	movq	%rax, %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEEC1EOS1_
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %r8
	movq	%rbx, %rcx
.LEHB131:
	call	_ZN13CrashReporter21processPendingReportsEP7QWidgetSt8functionIFvvEE
.LEHE131:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	jmp	.L655
.L654:
	movq	%rax, %rbx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB132:
	call	_Unwind_Resume
	nop
.LEHE132:
.L655:
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27468:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27468-.LLSDACSB27468
.LLSDACSB27468:
	.uleb128 .LEHB130-.LFB27468
	.uleb128 .LEHE130-.LEHB130
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB131-.LFB27468
	.uleb128 .LEHE131-.LEHB131
	.uleb128 .L654-.LFB27468
	.uleb128 0
	.uleb128 .LEHB132-.LFB27468
	.uleb128 .LEHE132-.LEHB132
	.uleb128 0
	.uleb128 0
.LLSDACSE27468:
	.text
	.seh_endproc
	.align 2
	.def	_ZZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvENKUlvE_clEv
_ZZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvENKUlvE_clEv:
.LFB27472:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidget
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEv
_ZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEv:
.LFB27471:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$88, %rsp
	.seh_stackalloc	88
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	leaq	8(%rax), %rbx
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rdx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEEC1IZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_vEEOT_
	leaq	-48(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB133:
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlSt8functionIFvvEEE_clES3_
.LEHE133:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	jmp	.L660
.L659:
	movq	%rax, %rbx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB134:
	call	_Unwind_Resume
	nop
.LEHE134:
.L660:
	addq	$88, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27471:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27471-.LLSDACSB27471
.LLSDACSB27471:
	.uleb128 .LEHB133-.LFB27471
	.uleb128 .LEHE133-.LEHB133
	.uleb128 .L659-.LFB27471
	.uleb128 0
	.uleb128 .LEHB134-.LFB27471
	.uleb128 .LEHE134-.LEHB134
	.uleb128 0
	.uleb128 0
.LLSDACSE27471:
	.text
	.seh_endproc
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEb
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEb:
.LFB27470:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$88, %rsp
	.seh_stackalloc	88
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	%edx, %eax
	movb	%al, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -16(%rbp)
	movq	32(%rbp), %rax
	movq	64(%rax), %rax
	movq	%rax, -8(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEEC1IZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_vEEOT_
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	leaq	-48(%rbp), %rax
	movq	%rax, %rdx
.LEHB135:
	call	_ZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEE
.LEHE135:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	movq	32(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
.LEHB136:
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEv
	jmp	.L664
.L663:
	movq	%rax, %rbx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
	nop
.LEHE136:
.L664:
	addq	$88, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27470:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27470-.LLSDACSB27470
.LLSDACSB27470:
	.uleb128 .LEHB135-.LFB27470
	.uleb128 .LEHE135-.LEHB135
	.uleb128 .L663-.LFB27470
	.uleb128 0
	.uleb128 .LEHB136-.LFB27470
	.uleb128 .LEHE136-.LEHB136
	.uleb128 0
	.uleb128 0
.LLSDACSE27470:
	.text
	.seh_endproc
	.align 2
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C2ERKS1_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C2ERKS1_
_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C2ERKS1_:
.LFB27478:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	24(%rbp), %rdx
	addq	$8, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	16(%rbp), %rax
	addq	$32, %rax
	movq	24(%rbp), %rdx
	addq	$32, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C1ERKS1_;	.scl	3;	.type	32;	.endef
	.set	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C1ERKS1_,_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C2ERKS1_
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_D2Ev
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_D2Ev:
.LFB27481:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_D1Ev,_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_D2Ev
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_PKcESt26is_member_function_pointerIS4_EEE:
	.space 1
	.text
	.align 2
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEv
_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEv:
.LFB27469:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%r12
	.seh_pushreg	%r12
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$160, %rsp
	.seh_stackalloc	160
	leaq	160(%rsp), %rbp
	.seh_setframe	%rbp, 160
	.seh_endprologue
	movq	%rcx, 48(%rbp)
	movq	48(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -80(%rbp)
	movq	48(%rbp), %rax
	leaq	8(%rax), %rdx
	leaq	-80(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C1ERKS1_
	movq	48(%rbp), %rax
	movq	64(%rax), %rax
	movq	%rax, -16(%rbp)
	movl	$0, %r12d
	movq	48(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %r9
	movq	.refptr._ZN10MainWindow18onboardingFinishedEb(%rip), %rsi
	movl	$0, %edi
	movq	48(%rbp), %rax
	movq	(%rax), %rdx
	leaq	-88(%rbp), %rax
	movq	%rsi, -112(%rbp)
	movq	%rdi, -104(%rbp)
	leaq	-112(%rbp), %r8
	movl	$0, 40(%rsp)
	leaq	-80(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%rax, %rcx
.LEHB137:
	call	_ZN7QObject7connectIM10MainWindowFvbEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESC_PKNSA_21ContextTypeForFunctorIT0_vE11ContextTypeEOSI_N2Qt14ConnectionTypeE
.LEHE137:
	leaq	-88(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QMetaObject10ConnectionD1Ev(%rip), %rax
	call	*%rax
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_D1Ev
	movq	48(%rbp), %rax
	movq	(%rax), %rax
	movl	$1, %edx
	movq	%rax, %rcx
.LEHB138:
	call	_ZN10MainWindow18showOnboardingPageEb
	jmp	.L671
.L670:
	movq	%rax, %rbx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_D1Ev
	testb	%r12b, %r12b
	je	.L669
	leaq	-80(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D1Ev
.L669:
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
	nop
.LEHE138:
.L671:
	addq	$160, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%r12
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27469:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27469-.LLSDACSB27469
.LLSDACSB27469:
	.uleb128 .LEHB137-.LFB27469
	.uleb128 .LEHE137-.LEHB137
	.uleb128 .L670-.LFB27469
	.uleb128 0
	.uleb128 .LEHB138-.LFB27469
	.uleb128 .LEHE138-.LEHB138
	.uleb128 0
	.uleb128 0
.LLSDACSE27469:
	.text
	.seh_endproc
	.align 2
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_D2Ev
_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_D2Ev:
.LFB27484:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_D1Ev,_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_D2Ev
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvENKUlvE_clEv
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvENKUlvE_clEv:
.LFB27487:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidget
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEv
_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEv:
.LFB27486:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$88, %rsp
	.seh_stackalloc	88
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	leaq	8(%rax), %rbx
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rdx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEEC1IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_vEEOT_
	leaq	-48(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB139:
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlSt8functionIFvvEEE_clES3_
.LEHE139:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	jmp	.L677
.L676:
	movq	%rax, %rbx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB140:
	call	_Unwind_Resume
	nop
.LEHE140:
.L677:
	addq	$88, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27486:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27486-.LLSDACSB27486
.LLSDACSB27486:
	.uleb128 .LEHB139-.LFB27486
	.uleb128 .LEHE139-.LEHB139
	.uleb128 .L676-.LFB27486
	.uleb128 0
	.uleb128 .LEHB140-.LFB27486
	.uleb128 .LEHE140-.LEHB140
	.uleb128 0
	.uleb128 0
.LLSDACSE27486:
	.text
	.seh_endproc
	.section .rdata,"dr"
	.align 2
.LC29:
	.ascii "\306Q\7Y>f:y;N\227z\343S\0\0"
.LC30:
	.ascii "\345\272\224\347\224\250\345\220\257\345\212\250\0"
.LC31:
	.ascii "\350\277\220\350\241\214\344\270\255\0"
	.align 2
.LC32:
	.ascii ";N\227z\343S\362]>f:y\0\0"
	.align 8
.LC33:
	.ascii "/T\250RAm\13z\214[\20b\10\377\16T\355~\25_\374[ \0/\0 \0lQJT \0/\0 \0\300h\345g\364f\260e\11\377\0\0"
	.align 2
.LC34:
	.ascii "h\0o\0m\0e\0\0\0"
	.text
	.align 2
	.def	_ZZZ4mainENKUlvE1_clEvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZ4mainENKUlvE1_clEvENKUlvE_clEv
_ZZZ4mainENKUlvE1_clEvENKUlvE_clEv:
.LFB27455:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$672, %rsp
	.seh_stackalloc	672
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 576(%rbp)
	leaq	16(%rbp), %rax
	leaq	.LC29(%rip), %rdx
	movq	%rdx, 536(%rbp)
	movq	536(%rbp), %rdx
	movl	$7, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	16(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	-16(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
.LEHB141:
	call	_ZN12_GLOBAL__N_114bbStartupTraceERK7QStringb
.LEHE141:
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	576(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
.LEHB142:
	call	_ZN21StartupProgressWidget11hideStartupEv
	movq	576(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	movq	__imp__ZN7QWidget4showEv(%rip), %rax
	call	*%rax
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	48(%rbp), %rax
	leaq	.LC30(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE142:
	leaq	48(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB143:
	call	_ZN18PerformanceMonitor14endMeasurementERK7QString
.LEHE143:
	leaq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.LEHB144:
	call	_ZN13CrashReporter8instanceEv
	movq	%rax, %rbx
	leaq	80(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC31(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
	call	*%rax
.LEHE144:
	leaq	80(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB145:
	call	_ZN13CrashReporter11setAppPhaseERK7QString
.LEHE145:
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	144(%rbp), %rax
	leaq	.LC32(%rip), %rdx
	movq	%rdx, 528(%rbp)
	movq	528(%rbp), %rdx
	movl	$6, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	144(%rbp), %rdx
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	112(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
.LEHB146:
	call	_ZN12_GLOBAL__N_114bbStartupTraceERK7QStringb
.LEHE146:
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	144(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	576(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
.LEHB147:
	call	_ZN12_GLOBAL__N_132requestAndroidStartupPermissionsEP7QWidget
.LEHE147:
	leaq	208(%rbp), %rax
	leaq	.LC33(%rip), %rdx
	movq	%rdx, 520(%rbp)
	movq	520(%rbp), %rdx
	movl	$24, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	208(%rbp), %rdx
	leaq	176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	176(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
.LEHB148:
	call	_ZN12_GLOBAL__N_114bbStartupTraceERK7QStringb
.LEHE148:
	leaq	176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	208(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
.LEHB149:
	call	_ZN9Telemetry8instanceEv
	movq	%rax, %rcx
	call	_ZN9Telemetry5startEv
	call	_ZN13CrashReporter8instanceEv
.LEHE149:
	movq	%rax, %rbx
	leaq	272(%rbp), %rax
	leaq	.LC34(%rip), %rdx
	movq	%rdx, 512(%rbp)
	movq	512(%rbp), %rdx
	movl	$4, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	272(%rbp), %rdx
	leaq	240(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	240(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB150:
	call	_ZN13CrashReporter14setCurrentPageERK7QString
.LEHE150:
	leaq	240(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	272(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	336(%rbp), %rax
	leaq	.LC34(%rip), %rdx
	movq	%rdx, 504(%rbp)
	movq	504(%rbp), %rdx
	movl	$4, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	336(%rbp), %rdx
	leaq	304(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	304(%rbp), %rax
	movq	%rax, %rcx
.LEHB151:
	call	_ZN9Telemetry8pageViewERK7QString
.LEHE151:
	leaq	304(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	336(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	576(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -80(%rbp)
	movq	576(%rbp), %rax
	leaq	24(%rax), %rdx
	leaq	-80(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	576(%rbp), %rax
	leaq	48(%rax), %rdx
	leaq	-80(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	576(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -24(%rbp)
	movq	576(%rbp), %rax
	movzbl	16(%rax), %eax
	testb	%al, %al
	je	.L684
	movq	576(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, 368(%rbp)
	leaq	-80(%rbp), %rax
	leaq	368(%rbp), %rdx
	leaq	8(%rdx), %rcx
	movq	%rax, %rdx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C1ERKS1_
	movq	-24(%rbp), %rax
	movq	%rax, 432(%rbp)
	movl	$0, %esi
	leaq	368(%rbp), %rax
	movq	%rax, %rdx
	movl	$400, %ecx
.LEHB152:
	call	_ZN6QTimer10singleShotIiZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EEvT_OT0_
.LEHE152:
	leaq	368(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_D1Ev
	jmp	.L685
.L684:
	movq	576(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, 480(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, 488(%rbp)
	leaq	480(%rbp), %rdx
	leaq	448(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEEC1IZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_vEEOT_
	movq	576(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	leaq	448(%rbp), %rax
	movq	%rax, %rdx
.LEHB153:
	call	_ZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEE
.LEHE153:
	leaq	448(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
.LEHB154:
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEv
.LEHE154:
.L685:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D1Ev
	jmp	.L707
.L697:
	movq	%rax, %rbx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB155:
	call	_Unwind_Resume
.L698:
	movq	%rax, %rbx
	leaq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L699:
	movq	%rax, %rbx
	leaq	80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L700:
	movq	%rax, %rbx
	leaq	112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	144(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L701:
	movq	%rax, %rbx
	leaq	176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	208(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L702:
	movq	%rax, %rbx
	leaq	240(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	272(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L703:
	movq	%rax, %rbx
	leaq	304(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	336(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L704:
	movq	%rax, %rbx
	leaq	368(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_D1Ev
	testb	%sil, %sil
	je	.L695
	leaq	368(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D1Ev
	jmp	.L695
.L706:
	movq	%rax, %rbx
	leaq	448(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt8functionIFvvEED1Ev
	jmp	.L695
.L705:
	movq	%rax, %rbx
.L695:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_D1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
	nop
.LEHE155:
.L707:
	addq	$672, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27455:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27455-.LLSDACSB27455
.LLSDACSB27455:
	.uleb128 .LEHB141-.LFB27455
	.uleb128 .LEHE141-.LEHB141
	.uleb128 .L697-.LFB27455
	.uleb128 0
	.uleb128 .LEHB142-.LFB27455
	.uleb128 .LEHE142-.LEHB142
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB143-.LFB27455
	.uleb128 .LEHE143-.LEHB143
	.uleb128 .L698-.LFB27455
	.uleb128 0
	.uleb128 .LEHB144-.LFB27455
	.uleb128 .LEHE144-.LEHB144
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB145-.LFB27455
	.uleb128 .LEHE145-.LEHB145
	.uleb128 .L699-.LFB27455
	.uleb128 0
	.uleb128 .LEHB146-.LFB27455
	.uleb128 .LEHE146-.LEHB146
	.uleb128 .L700-.LFB27455
	.uleb128 0
	.uleb128 .LEHB147-.LFB27455
	.uleb128 .LEHE147-.LEHB147
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB148-.LFB27455
	.uleb128 .LEHE148-.LEHB148
	.uleb128 .L701-.LFB27455
	.uleb128 0
	.uleb128 .LEHB149-.LFB27455
	.uleb128 .LEHE149-.LEHB149
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB150-.LFB27455
	.uleb128 .LEHE150-.LEHB150
	.uleb128 .L702-.LFB27455
	.uleb128 0
	.uleb128 .LEHB151-.LFB27455
	.uleb128 .LEHE151-.LEHB151
	.uleb128 .L703-.LFB27455
	.uleb128 0
	.uleb128 .LEHB152-.LFB27455
	.uleb128 .LEHE152-.LEHB152
	.uleb128 .L704-.LFB27455
	.uleb128 0
	.uleb128 .LEHB153-.LFB27455
	.uleb128 .LEHE153-.LEHB153
	.uleb128 .L706-.LFB27455
	.uleb128 0
	.uleb128 .LEHB154-.LFB27455
	.uleb128 .LEHE154-.LEHB154
	.uleb128 .L705-.LFB27455
	.uleb128 0
	.uleb128 .LEHB155-.LFB27455
	.uleb128 .LEHE155-.LEHB155
	.uleb128 0
	.uleb128 0
.LLSDACSE27455:
	.text
	.seh_endproc
	.align 2
	.def	_ZZZ4mainENKUlvE1_clEvENUlvE_D2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZ4mainENKUlvE1_clEvENUlvE_D2Ev
_ZZZ4mainENKUlvE1_clEvENUlvE_D2Ev:
.LFB27493:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$48, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	16(%rbp), %rax
	addq	$24, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZ4mainENKUlvE1_clEvENUlvE_D1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZZZ4mainENKUlvE1_clEvENUlvE_D1Ev,_ZZZ4mainENKUlvE1_clEvENUlvE_D2Ev
	.section .rdata,"dr"
.LC35:
	.ascii "\345\274\202\346\255\245\345\210\235\345\247\213\345\214\226\0"
.LC36:
	.ascii "[App]\0"
	.align 8
.LC37:
	.ascii "\345\274\202\346\255\245\345\210\235\345\247\213\345\214\226\345\256\214\346\210\220\345\220\216\346\230\276\347\244\272\344\270\273\347\252\227\345\217\243\0"
.LC38:
	.ascii "\345\220\257\345\212\250\345\256\214\346\210\220\0"
	.text
	.align 2
	.def	_ZZ4mainENKUlvE1_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZ4mainENKUlvE1_clEv
_ZZ4mainENKUlvE1_clEv:
.LFB27454:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$224, %rsp
	.seh_stackalloc	224
	leaq	224(%rsp), %rbp
	.seh_setframe	%rbp, 224
	.seh_endprologue
	movq	%rcx, 32(%rbp)
.LEHB156:
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	-176(%rbp), %rax
	leaq	.LC35(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE156:
	leaq	-176(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB157:
	call	_ZN18PerformanceMonitor14endMeasurementERK7QString
.LEHE157:
	leaq	-176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-144(%rbp), %rax
	movl	$0, %r9d
	movl	$0, %r8d
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN14QMessageLoggerC1EPKciS1_
	leaq	-152(%rbp), %rax
	leaq	-144(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK14QMessageLogger5debugEv(%rip), %rax
.LEHB158:
	call	*%rax
.LEHE158:
	leaq	-152(%rbp), %rax
	leaq	.LC36(%rip), %rdx
	movq	%rax, %rcx
.LEHB159:
	call	_ZN6QDebuglsEPKc
	movq	%rax, %rcx
	leaq	.LC37(%rip), %rax
	movq	%rax, %rdx
	call	_ZN6QDebuglsEPKc
.LEHE159:
	leaq	-152(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	(%rax), %rbx
	leaq	-112(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC38(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
.LEHB160:
	call	*%rax
.LEHE160:
	leaq	-112(%rbp), %rax
	movq	%rax, %r8
	movl	$100, %edx
	movq	%rbx, %rcx
.LEHB161:
	call	_ZN21StartupProgressWidget14updateProgressEiRK7QString
.LEHE161:
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, -80(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	(%rax), %rax
	movq	%rax, -72(%rbp)
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	movzbl	(%rax), %eax
	movb	%al, -64(%rbp)
	movq	32(%rbp), %rax
	movq	24(%rax), %rax
	leaq	-80(%rbp), %rdx
	leaq	24(%rdx), %rcx
	movq	%rax, %rdx
	call	_ZN7QStringC1ERKS_
	movq	32(%rbp), %rax
	movq	32(%rax), %rax
	leaq	-80(%rbp), %rdx
	leaq	48(%rdx), %rcx
	movq	%rax, %rdx
	call	_ZN7QStringC1ERKS_
	movl	$0, %esi
	leaq	-80(%rbp), %rax
	movq	%rax, %rdx
	movl	$0, %ecx
.LEHB162:
	call	_ZN6QTimer10singleShotIiZZ4mainENKUlvE1_clEvEUlvE_EEvT_OT0_
.LEHE162:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZ4mainENKUlvE1_clEvENUlvE_D1Ev
	jmp	.L719
.L715:
	movq	%rax, %rbx
	leaq	-176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB163:
	call	_Unwind_Resume
.L716:
	movq	%rax, %rbx
	leaq	-152(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L717:
	movq	%rax, %rbx
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.L718:
	movq	%rax, %rbx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZ4mainENKUlvE1_clEvENUlvE_D1Ev
	testb	%sil, %sil
	je	.L714
	leaq	-80(%rbp), %rax
	addq	$24, %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.L714:
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
	nop
.LEHE163:
.L719:
	addq	$224, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27454:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27454-.LLSDACSB27454
.LLSDACSB27454:
	.uleb128 .LEHB156-.LFB27454
	.uleb128 .LEHE156-.LEHB156
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB157-.LFB27454
	.uleb128 .LEHE157-.LEHB157
	.uleb128 .L715-.LFB27454
	.uleb128 0
	.uleb128 .LEHB158-.LFB27454
	.uleb128 .LEHE158-.LEHB158
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB159-.LFB27454
	.uleb128 .LEHE159-.LEHB159
	.uleb128 .L716-.LFB27454
	.uleb128 0
	.uleb128 .LEHB160-.LFB27454
	.uleb128 .LEHE160-.LEHB160
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB161-.LFB27454
	.uleb128 .LEHE161-.LEHB161
	.uleb128 .L717-.LFB27454
	.uleb128 0
	.uleb128 .LEHB162-.LFB27454
	.uleb128 .LEHE162-.LEHB162
	.uleb128 .L718-.LFB27454
	.uleb128 0
	.uleb128 .LEHB163-.LFB27454
	.uleb128 .LEHE163-.LEHB163
	.uleb128 0
	.uleb128 0
.LLSDACSE27454:
	.text
	.seh_endproc
	.def	__main;	.scl	2;	.type	32;	.endef
	.section .rdata,"dr"
	.align 8
.LC39:
	.ascii "=\0=\0=\0=\0=\0=\0=\0=\0=\0=\0 \0\333\217\13z/T\250R \0(\0m\0a\0i\0n\0 \0eQ\343S)\0 \0\204g\372^\366e\364\225 \0%\0"
	.ascii "1\0 \0=\0=\0=\0=\0=\0=\0=\0=\0=\0=\0\0\0"
	.align 8
.LC40:
	.ascii "D\0e\0c\0 \0"
	.ascii "1\0"
	.ascii "2\0 \0"
	.ascii "2\0"
	.ascii "0\0"
	.ascii "2\0"
	.ascii "6\0 \0"
	.ascii "1\0"
	.ascii "7\0:\0"
	.ascii "5\0"
	.ascii "0\0:\0"
	.ascii "4\0"
	.ascii "2\0\0\0"
	.align 8
.LC41:
	.ascii "Q\0A\0p\0p\0l\0i\0c\0a\0t\0i\0o\0n\0 \0\362]\33R\372^\0\0"
.LC42:
	.ascii ":/Images/icon.ico\0"
	.align 8
.LC43:
	.ascii "M\0i\0c\0r\0o\0s\0o\0f\0t\0 \0Y\0a\0H\0e\0i\0\0\0"
	.align 2
.LC44:
	.ascii "P\0i\0n\0g\0F\0a\0n\0g\0 \0S\0C\0\0\0"
	.align 2
.LC45:
	.ascii "S\0e\0g\0o\0e\0 \0U\0I\0\0\0"
	.align 2
.LC46:
	.ascii "A\0r\0i\0a\0l\0\0\0"
	.align 8
.LC47:
	.ascii "\344\270\273\351\242\230\347\256\241\347\220\206\345\231\250\345\267\262\345\210\235\345\247\213\345\214\226\345\271\266\345\272\224\347\224\250\346\240\267\345\274\217\350\241\250\0"
.LC48:
	.ascii "BlockBox\0"
.LC49:
	.ascii "onboarding/completed\0"
	.align 8
.LC50:
	.ascii "\346\255\243\345\234\250\345\210\235\345\247\213\345\214\226\346\225\260\346\215\256\347\233\256\345\275\225...\0"
.LC51:
	.ascii "\346\225\260\346\215\256\347\233\256\345\275\225\345\210\235\345\247\213\345\214\226\0"
.LC52:
	.ascii "\346\255\243\345\234\250\345\212\240\350\275\275\350\257\255\350\250\200\350\256\276\347\275\256...\0"
	.align 8
.LC53:
	.ascii "\350\257\255\350\250\200\347\256\241\347\220\206\345\231\250\345\267\262\345\220\214\346\255\245\345\210\235\345\247\213\345\214\226\0"
.LC54:
	.ascii "\350\265\204\346\272\220\350\267\257\345\276\204\357\274\232\0"
.LC55:
	.ascii ":\0"
.LC56:
	.ascii ":/translations\0"
.LC57:
	.ascii "\350\265\204\346\272\220\344\270\255\347\232\204\347\277\273\350\257\221\346\226\207\344\273\266\357\274\232\0"
.LC58:
	.ascii "\346\255\243\345\234\250\345\210\233\345\273\272\344\270\273\347\252\227\345\217\243...\0"
.LC59:
	.ascii "\344\270\273\347\252\227\345\217\243\345\210\235\345\247\213\345\214\226\0"
.LC60:
	.ascii "\346\255\243\345\234\250\346\243\200\346\265\213Java...\0"
.LC61:
	.ascii "Java \347\274\223\345\255\230\345\210\235\345\247\213\345\214\226\0"
.LC62:
	.ascii "Java \347\274\223\345\255\230\345\210\235\345\247\213\345\214\226\345\256\214\346\210\220\0"
	.text
	.globl	main
	.def	main;	.scl	2;	.type	32;	.endef
	.seh_proc	main
main:
.LFB27444:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%r15
	.seh_pushreg	%r15
	pushq	%r14
	.seh_pushreg	%r14
	pushq	%r13
	.seh_pushreg	%r13
	pushq	%r12
	.seh_pushreg	%r12
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	movl	$5864, %eax
	call	___chkstk_ms
	subq	%rax, %rsp
	.seh_stackalloc	5864
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movl	%ecx, 5808(%rbp)
	movq	%rdx, 5816(%rbp)
	call	__main
	leaq	3920(%rbp), %rax
	leaq	.LC39(%rip), %rdx
	movq	%rdx, 5688(%rbp)
	movq	5688(%rbp), %rdx
	movl	$44, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	3920(%rbp), %rdx
	leaq	3888(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	3950(%rbp), %rax
	movl	$32, %edx
	movq	%rax, %rcx
	call	_ZN5QCharC1IDsLb1EEET_
	leaq	3984(%rbp), %rax
	leaq	.LC40(%rip), %rdx
	movq	%rdx, 5696(%rbp)
	movq	5696(%rbp), %rdx
	movl	$20, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	3984(%rbp), %rdx
	leaq	3952(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	3856(%rbp), %rax
	leaq	3952(%rbp), %r8
	leaq	3888(%rbp), %rdx
	movzwl	3950(%rbp), %ecx
	movw	%cx, 32(%rsp)
	movl	$0, %r9d
	movq	%rax, %rcx
.LEHB164:
	call	_ZNK7QString3argIS_Lb1EEES_RKT_i5QChar
.LEHE164:
	leaq	3856(%rbp), %rax
	movl	$1, %edx
	movq	%rax, %rcx
.LEHB165:
	call	_ZN12_GLOBAL__N_114bbStartupTraceERK7QStringb
.LEHE165:
	leaq	3856(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	3952(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	3984(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	3888(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	3920(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	3848(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN14QSurfaceFormatC1Ev(%rip), %rax
.LEHB166:
	call	*%rax
.LEHE166:
	leaq	3848(%rbp), %rax
	movl	$3, %r8d
	movl	$3, %edx
	movq	%rax, %rcx
	movq	__imp__ZN14QSurfaceFormat10setVersionEii(%rip), %rax
.LEHB167:
	call	*%rax
	leaq	3848(%rbp), %rax
	movl	$1, %edx
	movq	%rax, %rcx
	movq	__imp__ZN14QSurfaceFormat10setProfileENS_20OpenGLContextProfileE(%rip), %rax
	call	*%rax
	leaq	3848(%rbp), %rax
	movl	$24, %edx
	movq	%rax, %rcx
	movq	__imp__ZN14QSurfaceFormat18setDepthBufferSizeEi(%rip), %rax
	call	*%rax
	leaq	3848(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	movq	__imp__ZN14QSurfaceFormat20setStencilBufferSizeEi(%rip), %rax
	call	*%rax
	leaq	3848(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	movq	__imp__ZN14QSurfaceFormat10setSamplesEi(%rip), %rax
	call	*%rax
	leaq	3848(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN14QSurfaceFormat16setDefaultFormatERKS_(%rip), %rax
	call	*%rax
	movq	5816(%rbp), %rdx
	leaq	3824(%rbp), %rax
	movl	$396033, %r9d
	movq	%rdx, %r8
	leaq	5808(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN12QApplicationC1ERiPPci(%rip), %rax
	call	*%rax
.LEHE167:
	leaq	4048(%rbp), %rax
	leaq	.LC41(%rip), %rdx
	movq	%rdx, 5680(%rbp)
	movq	5680(%rbp), %rdx
	movl	$16, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	4048(%rbp), %rdx
	leaq	4016(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	4016(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
.LEHB168:
	call	_ZN12_GLOBAL__N_114bbStartupTraceERK7QStringb
.LEHE168:
	leaq	4016(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4048(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	4080(%rbp), %rax
	leaq	.LC42(%rip), %rdx
	movq	%rax, %rcx
.LEHB169:
	call	_ZN7QStringC1EPKc
.LEHE169:
	leaq	4080(%rbp), %rdx
	leaq	4072(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QIconC1ERK7QString(%rip), %rax
.LEHB170:
	call	*%rax
.LEHE170:
	leaq	4072(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN15QGuiApplication13setWindowIconERK5QIcon(%rip), %rax
.LEHB171:
	call	*%rax
.LEHE171:
	leaq	4072(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QIconD1Ev(%rip), %rax
	call	*%rax
	leaq	4080(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN12QApplication4fontEv(%rip), %rax
.LEHB172:
	call	*%rax
.LEHE172:
	pxor	%xmm0, %xmm0
	movaps	%xmm0, 4112(%rbp)
	movq	%xmm0, 4128(%rbp)
	leaq	4112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringEC1Ev
	leaq	4176(%rbp), %rax
	leaq	.LC43(%rip), %rdx
	movq	%rdx, 5672(%rbp)
	movq	5672(%rbp), %rdx
	movl	$15, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	4176(%rbp), %rdx
	leaq	4144(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	4144(%rbp), %rdx
	leaq	4112(%rbp), %rax
	movq	%rax, %rcx
.LEHB173:
	call	_ZN5QListI7QStringElsEOS0_
.LEHE173:
	movq	%rax, %rbx
	leaq	4240(%rbp), %rax
	leaq	.LC44(%rip), %rdx
	movq	%rdx, 5664(%rbp)
	movq	5664(%rbp), %rdx
	movl	$11, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	4240(%rbp), %rdx
	leaq	4208(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	4208(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB174:
	call	_ZN5QListI7QStringElsEOS0_
.LEHE174:
	movq	%rax, %rbx
	leaq	4304(%rbp), %rax
	leaq	.LC45(%rip), %rdx
	movq	%rdx, 5656(%rbp)
	movq	5656(%rbp), %rdx
	movl	$8, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	4304(%rbp), %rdx
	leaq	4272(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	4272(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB175:
	call	_ZN5QListI7QStringElsEOS0_
.LEHE175:
	movq	%rax, %rbx
	leaq	4368(%rbp), %rax
	leaq	.LC46(%rip), %rdx
	movq	%rdx, 5648(%rbp)
	movq	5648(%rbp), %rdx
	movl	$5, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	4368(%rbp), %rdx
	leaq	4336(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	4336(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB176:
	call	_ZN5QListI7QStringElsEOS0_
	movq	%rax, %rdx
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFont11setFamiliesERK5QListI7QStringE(%rip), %rax
	call	*%rax
.LEHE176:
	leaq	4336(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4368(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	4272(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4304(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	4208(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4240(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	4144(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	4112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	leaq	-64(%rbp), %rax
	movl	$14, %edx
	movq	%rax, %rcx
	movq	__imp__ZN5QFont12setPixelSizeEi(%rip), %rax
.LEHB177:
	call	*%rax
	leaq	-64(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	movq	__imp__ZN12QApplication7setFontERK5QFontPKc(%rip), %rax
	call	*%rax
.LEHE177:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFontD1Ev(%rip), %rax
	call	*%rax
	leaq	3792(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9argumentsEv(%rip), %rax
.LEHB178:
	call	*%rax
.LEHE178:
	leaq	3760(%rbp), %rax
	leaq	3792(%rbp), %rdx
	movq	%rax, %rcx
.LEHB179:
	call	_ZN12_GLOBAL__N_119findJoinUrlArgumentERK5QListI7QStringE
.LEHE179:
	leaq	3728(%rbp), %rax
	leaq	3792(%rbp), %rdx
	movq	%rax, %rcx
.LEHB180:
	call	_ZN12_GLOBAL__N_127findQuickLaunchFileArgumentERK5QListI7QStringE
.LEHE180:
	leaq	3760(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	testb	%al, %al
	jne	.L728
	leaq	3728(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L729
.L728:
	movl	$1, %eax
	jmp	.L730
.L729:
	movl	$0, %eax
.L730:
	testb	%al, %al
	je	.L731
	movb	$1, 5727(%rbp)
	leaq	3760(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L732
	leaq	3760(%rbp), %rax
	movq	%rax, %rcx
.LEHB181:
	call	_ZN12_GLOBAL__N_124forwardToRunningInstanceERK7QString
	movb	%al, 5727(%rbp)
.L732:
	cmpb	$0, 5727(%rbp)
	je	.L733
	leaq	3728(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString7isEmptyEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L733
	movl	$1, %eax
	jmp	.L734
.L733:
	movl	$0, %eax
.L734:
	testb	%al, %al
	je	.L735
	leaq	4432(%rbp), %rax
	leaq	3728(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN4QDir20fromNativeSeparatorsERK7QString(%rip), %rax
	call	*%rax
.LEHE181:
	leaq	4496(%rbp), %rax
	leaq	_ZN12_GLOBAL__N_1L22kQuickLaunchFilePrefixE(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1ILy15EEERAT__Kc
	leaq	4464(%rbp), %rcx
	movq	4496(%rbp), %rax
	movq	4504(%rbp), %rdx
	movq	%rax, -80(%rbp)
	movq	%rdx, -72(%rbp)
	leaq	-80(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZN7QString10fromLatin1E14QByteArrayView(%rip), %rax
.LEHB182:
	call	*%rax
.LEHE182:
	leaq	4400(%rbp), %rax
	leaq	4432(%rbp), %rcx
	leaq	4464(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB183:
	call	_ZplO7QStringRKS_
.LEHE183:
	leaq	4400(%rbp), %rax
	movq	%rax, %rcx
.LEHB184:
	call	_ZN12_GLOBAL__N_124forwardToRunningInstanceERK7QString
.LEHE184:
	movb	%al, 5727(%rbp)
	leaq	4400(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4464(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4432(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.L735:
	cmpb	$0, 5727(%rbp)
	je	.L731
	movl	$0, %ebx
	jmp	.L736
.L731:
.LEHB185:
	call	_ZN12_GLOBAL__N_125registerBlockboxUrlSchemeEv
	movl	$0, %ecx
	call	_ZN18QuickLaunchManager23registerFileAssociationEP7QString
	call	_ZN14LauncherLogger7installEv
	call	_ZN13CrashReporter8instanceEv
	movq	%rax, %rcx
	call	_ZN13CrashReporter7installEv
	call	_ZN9Telemetry8instanceEv
	movq	%rax, %rcx
	call	_ZN9Telemetry7installEv
	movq	__imp__ZN16QCoreApplication11aboutToQuitENS_14QPrivateSignalE(%rip), %r14
	movl	$0, %r15d
	leaq	4520(%rbp), %rax
	movq	%r14, -80(%rbp)
	movq	%r15, -72(%rbp)
	leaq	4535(%rbp), %r8
	leaq	-80(%rbp), %rcx
	leaq	3824(%rbp), %rdx
	movq	%r8, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN7QObject7connectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_OT0_
	leaq	4520(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QMetaObject10ConnectionD1Ev(%rip), %rax
	call	*%rax
	call	_ZN13LowConfigMode8instanceEv
	movq	%rax, 5712(%rbp)
	call	_ZN21StartupProgressWidget8instanceEv
	movq	%rax, 3720(%rbp)
	movq	3720(%rbp), %rbx
	movq	5712(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK13LowConfigMode20areAnimationsEnabledEv
	movzbl	%al, %eax
	movl	%eax, %edx
	movq	%rbx, %rcx
	call	_ZN21StartupProgressWidget20setAnimationsEnabledEb
	movq	3720(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN21StartupProgressWidget11showStartupEv
	movq	3720(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN21StartupProgressWidget10applyThemeEv
	leaq	4544(%rbp), %rax
	movl	$0, %r9d
	movl	$0, %r8d
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN14QMessageLoggerC1EPKciS1_
	leaq	4536(%rbp), %rax
	leaq	4544(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK14QMessageLogger5debugEv(%rip), %rax
	call	*%rax
.LEHE185:
	leaq	4536(%rbp), %rax
	leaq	.LC36(%rip), %rdx
	movq	%rax, %rcx
.LEHB186:
	call	_ZN6QDebuglsEPKc
	movq	%rax, %rcx
	leaq	.LC47(%rip), %rax
	movq	%rax, %rdx
	call	_ZN6QDebuglsEPKc
.LEHE186:
	leaq	4536(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
.LEHB187:
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	4576(%rbp), %rax
	leaq	.LC30(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE187:
	leaq	4576(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB188:
	call	_ZN18PerformanceMonitor16startMeasurementERK7QString
.LEHE188:
	leaq	4576(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4656(%rbp), %rax
	leaq	.LC48(%rip), %rdx
	movq	%rax, %rcx
.LEHB189:
	call	_ZN7QStringC1EPKc
.LEHE189:
	leaq	4688(%rbp), %rax
	leaq	.LC48(%rip), %rdx
	movq	%rax, %rcx
.LEHB190:
	call	_ZN7QStringC1EPKc
.LEHE190:
	leaq	4656(%rbp), %rcx
	leaq	4688(%rbp), %rdx
	leaq	4640(%rbp), %rax
	movl	$0, %r9d
	movq	%rcx, %r8
	movq	%rax, %rcx
	movq	__imp__ZN9QSettingsC1ERK7QStringS2_P7QObject(%rip), %rax
.LEHB191:
	call	*%rax
.LEHE191:
	leaq	4720(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1Eb(%rip), %rax
	call	*%rax
	leaq	.LC49(%rip), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate21lengthHelperContainerIcLy21EEENSt9enable_ifIXeqstT_Li1EExE4typeERAT0__KS2_
	movq	%rax, %rcx
	leaq	.LC49(%rip), %rax
	movq	%rax, 5640(%rbp)
	movq	5640(%rbp), %rdx
	leaq	4752(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1IcLb1EEEPKT_x
	nop
	leaq	4608(%rbp), %rcx
	movq	4752(%rbp), %rax
	movq	4760(%rbp), %rdx
	movq	%rax, -80(%rbp)
	movq	%rdx, -72(%rbp)
	leaq	4720(%rbp), %r8
	leaq	-80(%rbp), %rdx
	leaq	4640(%rbp), %rax
	movq	%r8, %r9
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	__imp__ZNK9QSettings5valueE14QAnyStringViewRK8QVariant(%rip), %rax
.LEHB192:
	call	*%rax
.LEHE192:
	leaq	4608(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZNK8QVariant6toBoolEv(%rip), %rax
.LEHB193:
	call	*%rax
.LEHE193:
	xorl	$1, %eax
	movb	%al, 3719(%rbp)
	leaq	4608(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	leaq	4720(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	leaq	4640(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QSettingsD1Ev(%rip), %rax
	call	*%rax
	leaq	4688(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4656(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	3720(%rbp), %rbx
	leaq	4768(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC50(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
.LEHB194:
	call	*%rax
.LEHE194:
	leaq	4768(%rbp), %rax
	movq	%rax, %r8
	movl	$10, %edx
	movq	%rbx, %rcx
.LEHB195:
	call	_ZN21StartupProgressWidget14updateProgressEiRK7QString
.LEHE195:
	leaq	4768(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.LEHB196:
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	4800(%rbp), %rax
	leaq	.LC51(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE196:
	leaq	4800(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB197:
	call	_ZN18PerformanceMonitor16startMeasurementERK7QString
.LEHE197:
	leaq	4800(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4832(%rbp), %rax
	movq	%rax, %rcx
.LEHB198:
	call	_ZN8Platform16getDataDirectoryEv
	leaq	4832(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	4864(%rbp), %rax
	leaq	.LC51(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE198:
	leaq	4864(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB199:
	call	_ZN18PerformanceMonitor14endMeasurementERK7QString
.LEHE199:
	leaq	4864(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	3720(%rbp), %rbx
	leaq	4896(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC52(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
.LEHB200:
	call	*%rax
.LEHE200:
	leaq	4896(%rbp), %rax
	movq	%rax, %r8
	movl	$15, %edx
	movq	%rbx, %rcx
.LEHB201:
	call	_ZN21StartupProgressWidget14updateProgressEiRK7QString
.LEHE201:
	leaq	4896(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.LEHB202:
	call	_ZN15LanguageManager8instanceEv
	movq	%rax, %rcx
	call	_ZN15LanguageManager16loadLanguageSyncEv
	leaq	4928(%rbp), %rax
	movl	$0, %r9d
	movl	$0, %r8d
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN14QMessageLoggerC1EPKciS1_
	leaq	4920(%rbp), %rax
	leaq	4928(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK14QMessageLogger5debugEv(%rip), %rax
	call	*%rax
.LEHE202:
	leaq	4920(%rbp), %rax
	leaq	.LC36(%rip), %rdx
	movq	%rax, %rcx
.LEHB203:
	call	_ZN6QDebuglsEPKc
	movq	%rax, %rcx
	leaq	.LC53(%rip), %rax
	movq	%rax, %rdx
	call	_ZN6QDebuglsEPKc
.LEHE203:
	leaq	4920(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	leaq	4992(%rbp), %rax
	movl	$0, %r9d
	movl	$0, %r8d
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN14QMessageLoggerC1EPKciS1_
	leaq	4984(%rbp), %rax
	leaq	4992(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK14QMessageLogger5debugEv(%rip), %rax
.LEHB204:
	call	*%rax
.LEHE204:
	leaq	4984(%rbp), %rax
	leaq	.LC36(%rip), %rdx
	movq	%rax, %rcx
.LEHB205:
	call	_ZN6QDebuglsEPKc
	movq	%rax, %rcx
	leaq	.LC54(%rip), %rax
	movq	%rax, %rdx
	call	_ZN6QDebuglsEPKc
.LEHE205:
	movq	%rax, %rdx
	leaq	4976(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QDebugC1ERKS_
	leaq	5056(%rbp), %rax
	leaq	.LC55(%rip), %rdx
	movq	%rax, %rcx
.LEHB206:
	call	_ZN7QStringC1EPKc
.LEHE206:
	leaq	5024(%rbp), %rax
	leaq	5056(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN4QDir11searchPathsERK7QString(%rip), %rax
.LEHB207:
	call	*%rax
.LEHE207:
	leaq	4968(%rbp), %rax
	leaq	5024(%rbp), %rcx
	leaq	4976(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB208:
	call	_ZlsI7QStringENSt9enable_ifIX13conjunction_vISt11disjunctionIJSt10is_base_ofI5QListIT_ES5_EN11QTypeTraits20has_ostream_operatorI6QDebugS5_vEEEEEESA_E4typeESA_RKS6_
.LEHE208:
	leaq	4968(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	leaq	5024(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	leaq	5056(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4976(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	leaq	4984(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	leaq	5088(%rbp), %rax
	leaq	.LC56(%rip), %rdx
	movq	%rax, %rcx
.LEHB209:
	call	_ZN7QStringC1EPKc
.LEHE209:
	leaq	5088(%rbp), %rdx
	leaq	3704(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN4QDirC1ERK7QString(%rip), %rax
.LEHB210:
	call	*%rax
.LEHE210:
	leaq	5088(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	5136(%rbp), %rax
	movl	$0, %r9d
	movl	$0, %r8d
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN14QMessageLoggerC1EPKciS1_
	leaq	5128(%rbp), %rax
	leaq	5136(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK14QMessageLogger5debugEv(%rip), %rax
.LEHB211:
	call	*%rax
.LEHE211:
	leaq	5128(%rbp), %rax
	leaq	.LC36(%rip), %rdx
	movq	%rax, %rcx
.LEHB212:
	call	_ZN6QDebuglsEPKc
	movq	%rax, %rcx
	leaq	.LC57(%rip), %rax
	movq	%rax, %rdx
	call	_ZN6QDebuglsEPKc
.LEHE212:
	movq	%rax, %rdx
	leaq	5120(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QDebugC1ERKS_
	leaq	5192(%rbp), %rax
	movl	$-1, %edx
	movq	%rax, %rcx
	call	_ZN6QFlagsIN4QDir8SortFlagEEC1ES1_
	leaq	5196(%rbp), %rax
	movl	$-1, %edx
	movq	%rax, %rcx
	call	_ZN6QFlagsIN4QDir6FilterEEC1ES1_
	leaq	5168(%rbp), %rax
	movl	5192(%rbp), %r8d
	movl	5196(%rbp), %ecx
	leaq	3704(%rbp), %rdx
	movl	%r8d, %r9d
	movl	%ecx, %r8d
	movq	%rax, %rcx
	movq	__imp__ZNK4QDir9entryListE6QFlagsINS_6FilterEES0_INS_8SortFlagEE(%rip), %rax
.LEHB213:
	call	*%rax
.LEHE213:
	leaq	5112(%rbp), %rax
	leaq	5168(%rbp), %rcx
	leaq	5120(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB214:
	call	_ZlsI7QStringENSt9enable_ifIX13conjunction_vISt11disjunctionIJSt10is_base_ofI5QListIT_ES5_EN11QTypeTraits20has_ostream_operatorI6QDebugS5_vEEEEEESA_E4typeESA_RKS6_
.LEHE214:
	leaq	5112(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	leaq	5168(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	leaq	5120(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	leaq	5128(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	movq	3720(%rbp), %rbx
	leaq	5200(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC58(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
.LEHB215:
	call	*%rax
.LEHE215:
	leaq	5200(%rbp), %rax
	movq	%rax, %r8
	movl	$20, %edx
	movq	%rbx, %rcx
.LEHB216:
	call	_ZN21StartupProgressWidget14updateProgressEiRK7QString
.LEHE216:
	leaq	5200(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.LEHB217:
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	5232(%rbp), %rax
	leaq	.LC59(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE217:
	leaq	5232(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB218:
	call	_ZN18PerformanceMonitor16startMeasurementERK7QString
.LEHE218:
	leaq	5232(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-16(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
.LEHB219:
	call	_ZN10MainWindowC1EP7QWidget
.LEHE219:
.LEHB220:
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	5264(%rbp), %rax
	leaq	.LC59(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE220:
	leaq	5264(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB221:
	call	_ZN18PerformanceMonitor14endMeasurementERK7QString
.LEHE221:
	leaq	5264(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movl	$16, %ecx
.LEHB222:
	call	_Znwy
.LEHE222:
	movq	%rax, %rbx
	movl	$1, %r14d
	leaq	3824(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZN12QLocalServerC1EP7QObject(%rip), %rax
.LEHB223:
	call	*%rax
.LEHE223:
	movq	%rbx, 5704(%rbp)
	leaq	5328(%rbp), %rax
	leaq	_ZN12_GLOBAL__N_1L18kJoinIpcServerNameE(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1ILy18EEERAT__Kc
	leaq	5296(%rbp), %rcx
	movq	5328(%rbp), %rax
	movq	5336(%rbp), %rdx
	movq	%rax, -80(%rbp)
	movq	%rdx, -72(%rbp)
	leaq	-80(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZN7QString10fromLatin1E14QByteArrayView(%rip), %rax
.LEHB224:
	call	*%rax
.LEHE224:
	leaq	5296(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN12QLocalServer12removeServerERK7QString(%rip), %rax
.LEHB225:
	call	*%rax
.LEHE225:
	leaq	5296(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	5704(%rbp), %rbx
	leaq	5376(%rbp), %rax
	leaq	_ZN12_GLOBAL__N_1L18kJoinIpcServerNameE(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1ILy18EEERAT__Kc
	leaq	5344(%rbp), %rcx
	movq	5376(%rbp), %rax
	movq	5384(%rbp), %rdx
	movq	%rax, -80(%rbp)
	movq	%rdx, -72(%rbp)
	leaq	-80(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZN7QString10fromLatin1E14QByteArrayView(%rip), %rax
.LEHB226:
	call	*%rax
.LEHE226:
	leaq	5344(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZN12QLocalServer6listenERK7QString(%rip), %rax
.LEHB227:
	call	*%rax
.LEHE227:
	movl	%eax, %ebx
	leaq	5344(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	testb	%bl, %bl
	je	.L738
	leaq	-16(%rbp), %rax
	movq	%rax, 5408(%rbp)
	movq	5704(%rbp), %rax
	movq	%rax, 5416(%rbp)
	movq	__imp__ZN12QLocalServer13newConnectionEv(%rip), %r12
	movl	$0, %r13d
	leaq	5400(%rbp), %rax
	movq	%r12, -80(%rbp)
	movq	%r13, -72(%rbp)
	leaq	5408(%rbp), %r8
	leaq	-80(%rbp), %rcx
	movq	5704(%rbp), %rdx
	movq	%r8, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB228:
	call	_ZN7QObject7connectIM12QLocalServerFvvEZ4mainEUlvE0_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_OT0_
	leaq	5400(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QMetaObject10ConnectionD1Ev(%rip), %rax
	call	*%rax
	jmp	.L739
.L738:
	movq	5704(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN7QObject11deleteLaterEv(%rip), %rax
	call	*%rax
.L739:
	call	_ZN19ContentFavoriteSync8instanceEv
	movq	3720(%rbp), %rbx
	leaq	5424(%rbp), %rax
	movl	$-1, 32(%rsp)
	movl	$0, %r9d
	leaq	.LC60(%rip), %r8
	leaq	.LC10(%rip), %rdx
	movq	%rax, %rcx
	movq	__imp__ZN16QCoreApplication9translateEPKcS1_S1_i(%rip), %rax
	call	*%rax
.LEHE228:
	leaq	5424(%rbp), %rax
	movq	%rax, %r8
	movl	$25, %edx
	movq	%rbx, %rcx
.LEHB229:
	call	_ZN21StartupProgressWidget14updateProgressEiRK7QString
.LEHE229:
	leaq	5424(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.LEHB230:
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	5456(%rbp), %rax
	leaq	.LC61(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE230:
	leaq	5456(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB231:
	call	_ZN18PerformanceMonitor16startMeasurementERK7QString
.LEHE231:
	leaq	5456(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
.LEHB232:
	call	_ZN12GameLauncher8instanceEv
	movq	%rax, %rcx
	call	_ZN12GameLauncher13initJavaCacheEv
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	5488(%rbp), %rax
	leaq	.LC61(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE232:
	leaq	5488(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB233:
	call	_ZN18PerformanceMonitor14endMeasurementERK7QString
.LEHE233:
	leaq	5488(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	5520(%rbp), %rax
	movl	$0, %r9d
	movl	$0, %r8d
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN14QMessageLoggerC1EPKciS1_
	leaq	5512(%rbp), %rax
	leaq	5520(%rbp), %rdx
	movq	%rax, %rcx
	movq	__imp__ZNK14QMessageLogger5debugEv(%rip), %rax
.LEHB234:
	call	*%rax
.LEHE234:
	leaq	5512(%rbp), %rax
	leaq	.LC36(%rip), %rdx
	movq	%rax, %rcx
.LEHB235:
	call	_ZN6QDebuglsEPKc
	movq	%rax, %rcx
	leaq	.LC62(%rip), %rax
	movq	%rax, %rdx
	call	_ZN6QDebuglsEPKc
.LEHE235:
	leaq	5512(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	leaq	-48(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
.LEHB236:
	call	_ZN16AsyncInitializerC1EP7QObject
.LEHE236:
	leaq	3720(%rbp), %rax
	movq	%rax, 5568(%rbp)
	leaq	-16(%rbp), %rax
	movq	%rax, 5576(%rbp)
	leaq	3719(%rbp), %rax
	movq	%rax, 5584(%rbp)
	leaq	3760(%rbp), %rax
	movq	%rax, 5592(%rbp)
	leaq	3728(%rbp), %rax
	movq	%rax, 5600(%rbp)
	movq	.refptr._ZN16AsyncInitializer25allInitializationFinishedEv(%rip), %rsi
	movl	$0, %edi
	leaq	5560(%rbp), %rax
	movq	%rsi, -80(%rbp)
	movq	%rdi, -72(%rbp)
	leaq	5568(%rbp), %r8
	leaq	-80(%rbp), %rcx
	leaq	-48(%rbp), %rdx
	movq	%r8, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
.LEHB237:
	call	_ZN7QObject7connectIM16AsyncInitializerFvvEZ4mainEUlvE1_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_OT0_
	leaq	5560(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN11QMetaObject10ConnectionD1Ev(%rip), %rax
	call	*%rax
	call	_ZN18PerformanceMonitor8instanceEv
	movq	%rax, %rbx
	leaq	5616(%rbp), %rax
	leaq	.LC35(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1EPKc
.LEHE237:
	leaq	5616(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB238:
	call	_ZN18PerformanceMonitor16startMeasurementERK7QString
.LEHE238:
	leaq	5616(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
.LEHB239:
	call	_ZN16AsyncInitializer24startAsyncInitializationEv
	movq	__imp__ZN12QApplication4execEv(%rip), %rax
	call	*%rax
.LEHE239:
	movl	%eax, %ebx
	nop
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN16AsyncInitializerD1Ev
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10MainWindowD1Ev
	leaq	3704(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN4QDirD1Ev(%rip), %rax
	call	*%rax
.L736:
	leaq	3728(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	3760(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	3792(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	leaq	3824(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN12QApplicationD1Ev(%rip), %rax
	call	*%rax
	leaq	3848(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN14QSurfaceFormatD1Ev(%rip), %rax
	call	*%rax
	movl	%ebx, %eax
	jmp	.L844
.L794:
	movq	%rax, %rbx
	leaq	3856(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L742
.L793:
	movq	%rax, %rbx
.L742:
	leaq	3952(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	3984(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	3888(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	3920(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB240:
	call	_Unwind_Resume
.L796:
	movq	%rax, %rbx
	leaq	4016(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4048(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	jmp	.L744
.L799:
	movq	%rax, %rbx
	leaq	4072(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QIconD1Ev(%rip), %rax
	call	*%rax
	jmp	.L746
.L798:
	movq	%rax, %rbx
.L746:
	leaq	4080(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L744
.L803:
	movq	%rax, %rbx
	leaq	4336(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4368(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	jmp	.L748
.L802:
	movq	%rax, %rbx
.L748:
	leaq	4272(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4304(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	jmp	.L749
.L801:
	movq	%rax, %rbx
.L749:
	leaq	4208(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4240(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	jmp	.L750
.L800:
	movq	%rax, %rbx
.L750:
	leaq	4144(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	4176(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
	leaq	4112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	jmp	.L751
.L804:
	movq	%rax, %rbx
.L751:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN5QFontD1Ev(%rip), %rax
	call	*%rax
	jmp	.L744
.L810:
	movq	%rax, %rbx
	leaq	4400(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L753
.L809:
	movq	%rax, %rbx
.L753:
	leaq	4464(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L754
.L808:
	movq	%rax, %rbx
.L754:
	leaq	4432(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L755
.L811:
	movq	%rax, %rbx
	leaq	4536(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	jmp	.L755
.L812:
	movq	%rax, %rbx
	leaq	4576(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L755
.L816:
	movq	%rax, %rbx
	leaq	4608(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	jmp	.L759
.L815:
	movq	%rax, %rbx
.L759:
	leaq	4720(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	leaq	4640(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN9QSettingsD1Ev(%rip), %rax
	call	*%rax
	jmp	.L760
.L814:
	movq	%rax, %rbx
.L760:
	leaq	4688(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L761
.L813:
	movq	%rax, %rbx
.L761:
	leaq	4656(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L755
.L817:
	movq	%rax, %rbx
	leaq	4768(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L755
.L818:
	movq	%rax, %rbx
	leaq	4800(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L755
.L819:
	movq	%rax, %rbx
	leaq	4864(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L755
.L820:
	movq	%rax, %rbx
	leaq	4896(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L755
.L821:
	movq	%rax, %rbx
	leaq	4920(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	jmp	.L755
.L825:
	movq	%rax, %rbx
	leaq	5024(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	jmp	.L768
.L824:
	movq	%rax, %rbx
.L768:
	leaq	5056(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L769
.L823:
	movq	%rax, %rbx
.L769:
	leaq	4976(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	jmp	.L770
.L822:
	movq	%rax, %rbx
.L770:
	leaq	4984(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	jmp	.L755
.L826:
	movq	%rax, %rbx
	leaq	5088(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L755
.L829:
	movq	%rax, %rbx
	leaq	5168(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	jmp	.L773
.L828:
	movq	%rax, %rbx
.L773:
	leaq	5120(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	jmp	.L774
.L827:
	movq	%rax, %rbx
.L774:
	leaq	5128(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	jmp	.L775
.L831:
	movq	%rax, %rbx
	leaq	5200(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L775
.L832:
	movq	%rax, %rbx
	leaq	5232(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L775
.L834:
	movq	%rax, %rbx
	leaq	5264(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L779
.L835:
	movq	%rax, %rsi
	testb	%r14b, %r14b
	je	.L781
	movl	$16, %edx
	movq	%rbx, %rcx
	call	_ZdlPvy
.L781:
	movq	%rsi, %rbx
	jmp	.L779
.L836:
	movq	%rax, %rbx
	leaq	5296(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L779
.L837:
	movq	%rax, %rbx
	leaq	5344(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L779
.L838:
	movq	%rax, %rbx
	leaq	5424(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L779
.L839:
	movq	%rax, %rbx
	leaq	5456(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L779
.L840:
	movq	%rax, %rbx
	leaq	5488(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L779
.L841:
	movq	%rax, %rbx
	leaq	5512(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	jmp	.L779
.L843:
	movq	%rax, %rbx
	leaq	5616(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L789
.L842:
	movq	%rax, %rbx
.L789:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN16AsyncInitializerD1Ev
	jmp	.L779
.L833:
	movq	%rax, %rbx
.L779:
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10MainWindowD1Ev
	jmp	.L775
.L830:
	movq	%rax, %rbx
.L775:
	leaq	3704(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN4QDirD1Ev(%rip), %rax
	call	*%rax
	jmp	.L755
.L807:
	movq	%rax, %rbx
.L755:
	leaq	3728(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L790
.L806:
	movq	%rax, %rbx
.L790:
	leaq	3760(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L791
.L805:
	movq	%rax, %rbx
.L791:
	leaq	3792(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringED1Ev
	jmp	.L744
.L797:
	movq	%rax, %rbx
.L744:
	leaq	3824(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN12QApplicationD1Ev(%rip), %rax
	call	*%rax
	jmp	.L792
.L795:
	movq	%rax, %rbx
.L792:
	leaq	3848(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN14QSurfaceFormatD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
	call	_Unwind_Resume
.LEHE240:
.L844:
	addq	$5864, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%r12
	popq	%r13
	popq	%r14
	popq	%r15
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA27444:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE27444-.LLSDACSB27444
.LLSDACSB27444:
	.uleb128 .LEHB164-.LFB27444
	.uleb128 .LEHE164-.LEHB164
	.uleb128 .L793-.LFB27444
	.uleb128 0
	.uleb128 .LEHB165-.LFB27444
	.uleb128 .LEHE165-.LEHB165
	.uleb128 .L794-.LFB27444
	.uleb128 0
	.uleb128 .LEHB166-.LFB27444
	.uleb128 .LEHE166-.LEHB166
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB167-.LFB27444
	.uleb128 .LEHE167-.LEHB167
	.uleb128 .L795-.LFB27444
	.uleb128 0
	.uleb128 .LEHB168-.LFB27444
	.uleb128 .LEHE168-.LEHB168
	.uleb128 .L796-.LFB27444
	.uleb128 0
	.uleb128 .LEHB169-.LFB27444
	.uleb128 .LEHE169-.LEHB169
	.uleb128 .L797-.LFB27444
	.uleb128 0
	.uleb128 .LEHB170-.LFB27444
	.uleb128 .LEHE170-.LEHB170
	.uleb128 .L798-.LFB27444
	.uleb128 0
	.uleb128 .LEHB171-.LFB27444
	.uleb128 .LEHE171-.LEHB171
	.uleb128 .L799-.LFB27444
	.uleb128 0
	.uleb128 .LEHB172-.LFB27444
	.uleb128 .LEHE172-.LEHB172
	.uleb128 .L797-.LFB27444
	.uleb128 0
	.uleb128 .LEHB173-.LFB27444
	.uleb128 .LEHE173-.LEHB173
	.uleb128 .L800-.LFB27444
	.uleb128 0
	.uleb128 .LEHB174-.LFB27444
	.uleb128 .LEHE174-.LEHB174
	.uleb128 .L801-.LFB27444
	.uleb128 0
	.uleb128 .LEHB175-.LFB27444
	.uleb128 .LEHE175-.LEHB175
	.uleb128 .L802-.LFB27444
	.uleb128 0
	.uleb128 .LEHB176-.LFB27444
	.uleb128 .LEHE176-.LEHB176
	.uleb128 .L803-.LFB27444
	.uleb128 0
	.uleb128 .LEHB177-.LFB27444
	.uleb128 .LEHE177-.LEHB177
	.uleb128 .L804-.LFB27444
	.uleb128 0
	.uleb128 .LEHB178-.LFB27444
	.uleb128 .LEHE178-.LEHB178
	.uleb128 .L797-.LFB27444
	.uleb128 0
	.uleb128 .LEHB179-.LFB27444
	.uleb128 .LEHE179-.LEHB179
	.uleb128 .L805-.LFB27444
	.uleb128 0
	.uleb128 .LEHB180-.LFB27444
	.uleb128 .LEHE180-.LEHB180
	.uleb128 .L806-.LFB27444
	.uleb128 0
	.uleb128 .LEHB181-.LFB27444
	.uleb128 .LEHE181-.LEHB181
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB182-.LFB27444
	.uleb128 .LEHE182-.LEHB182
	.uleb128 .L808-.LFB27444
	.uleb128 0
	.uleb128 .LEHB183-.LFB27444
	.uleb128 .LEHE183-.LEHB183
	.uleb128 .L809-.LFB27444
	.uleb128 0
	.uleb128 .LEHB184-.LFB27444
	.uleb128 .LEHE184-.LEHB184
	.uleb128 .L810-.LFB27444
	.uleb128 0
	.uleb128 .LEHB185-.LFB27444
	.uleb128 .LEHE185-.LEHB185
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB186-.LFB27444
	.uleb128 .LEHE186-.LEHB186
	.uleb128 .L811-.LFB27444
	.uleb128 0
	.uleb128 .LEHB187-.LFB27444
	.uleb128 .LEHE187-.LEHB187
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB188-.LFB27444
	.uleb128 .LEHE188-.LEHB188
	.uleb128 .L812-.LFB27444
	.uleb128 0
	.uleb128 .LEHB189-.LFB27444
	.uleb128 .LEHE189-.LEHB189
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB190-.LFB27444
	.uleb128 .LEHE190-.LEHB190
	.uleb128 .L813-.LFB27444
	.uleb128 0
	.uleb128 .LEHB191-.LFB27444
	.uleb128 .LEHE191-.LEHB191
	.uleb128 .L814-.LFB27444
	.uleb128 0
	.uleb128 .LEHB192-.LFB27444
	.uleb128 .LEHE192-.LEHB192
	.uleb128 .L815-.LFB27444
	.uleb128 0
	.uleb128 .LEHB193-.LFB27444
	.uleb128 .LEHE193-.LEHB193
	.uleb128 .L816-.LFB27444
	.uleb128 0
	.uleb128 .LEHB194-.LFB27444
	.uleb128 .LEHE194-.LEHB194
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB195-.LFB27444
	.uleb128 .LEHE195-.LEHB195
	.uleb128 .L817-.LFB27444
	.uleb128 0
	.uleb128 .LEHB196-.LFB27444
	.uleb128 .LEHE196-.LEHB196
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB197-.LFB27444
	.uleb128 .LEHE197-.LEHB197
	.uleb128 .L818-.LFB27444
	.uleb128 0
	.uleb128 .LEHB198-.LFB27444
	.uleb128 .LEHE198-.LEHB198
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB199-.LFB27444
	.uleb128 .LEHE199-.LEHB199
	.uleb128 .L819-.LFB27444
	.uleb128 0
	.uleb128 .LEHB200-.LFB27444
	.uleb128 .LEHE200-.LEHB200
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB201-.LFB27444
	.uleb128 .LEHE201-.LEHB201
	.uleb128 .L820-.LFB27444
	.uleb128 0
	.uleb128 .LEHB202-.LFB27444
	.uleb128 .LEHE202-.LEHB202
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB203-.LFB27444
	.uleb128 .LEHE203-.LEHB203
	.uleb128 .L821-.LFB27444
	.uleb128 0
	.uleb128 .LEHB204-.LFB27444
	.uleb128 .LEHE204-.LEHB204
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB205-.LFB27444
	.uleb128 .LEHE205-.LEHB205
	.uleb128 .L822-.LFB27444
	.uleb128 0
	.uleb128 .LEHB206-.LFB27444
	.uleb128 .LEHE206-.LEHB206
	.uleb128 .L823-.LFB27444
	.uleb128 0
	.uleb128 .LEHB207-.LFB27444
	.uleb128 .LEHE207-.LEHB207
	.uleb128 .L824-.LFB27444
	.uleb128 0
	.uleb128 .LEHB208-.LFB27444
	.uleb128 .LEHE208-.LEHB208
	.uleb128 .L825-.LFB27444
	.uleb128 0
	.uleb128 .LEHB209-.LFB27444
	.uleb128 .LEHE209-.LEHB209
	.uleb128 .L807-.LFB27444
	.uleb128 0
	.uleb128 .LEHB210-.LFB27444
	.uleb128 .LEHE210-.LEHB210
	.uleb128 .L826-.LFB27444
	.uleb128 0
	.uleb128 .LEHB211-.LFB27444
	.uleb128 .LEHE211-.LEHB211
	.uleb128 .L830-.LFB27444
	.uleb128 0
	.uleb128 .LEHB212-.LFB27444
	.uleb128 .LEHE212-.LEHB212
	.uleb128 .L827-.LFB27444
	.uleb128 0
	.uleb128 .LEHB213-.LFB27444
	.uleb128 .LEHE213-.LEHB213
	.uleb128 .L828-.LFB27444
	.uleb128 0
	.uleb128 .LEHB214-.LFB27444
	.uleb128 .LEHE214-.LEHB214
	.uleb128 .L829-.LFB27444
	.uleb128 0
	.uleb128 .LEHB215-.LFB27444
	.uleb128 .LEHE215-.LEHB215
	.uleb128 .L830-.LFB27444
	.uleb128 0
	.uleb128 .LEHB216-.LFB27444
	.uleb128 .LEHE216-.LEHB216
	.uleb128 .L831-.LFB27444
	.uleb128 0
	.uleb128 .LEHB217-.LFB27444
	.uleb128 .LEHE217-.LEHB217
	.uleb128 .L830-.LFB27444
	.uleb128 0
	.uleb128 .LEHB218-.LFB27444
	.uleb128 .LEHE218-.LEHB218
	.uleb128 .L832-.LFB27444
	.uleb128 0
	.uleb128 .LEHB219-.LFB27444
	.uleb128 .LEHE219-.LEHB219
	.uleb128 .L830-.LFB27444
	.uleb128 0
	.uleb128 .LEHB220-.LFB27444
	.uleb128 .LEHE220-.LEHB220
	.uleb128 .L833-.LFB27444
	.uleb128 0
	.uleb128 .LEHB221-.LFB27444
	.uleb128 .LEHE221-.LEHB221
	.uleb128 .L834-.LFB27444
	.uleb128 0
	.uleb128 .LEHB222-.LFB27444
	.uleb128 .LEHE222-.LEHB222
	.uleb128 .L833-.LFB27444
	.uleb128 0
	.uleb128 .LEHB223-.LFB27444
	.uleb128 .LEHE223-.LEHB223
	.uleb128 .L835-.LFB27444
	.uleb128 0
	.uleb128 .LEHB224-.LFB27444
	.uleb128 .LEHE224-.LEHB224
	.uleb128 .L833-.LFB27444
	.uleb128 0
	.uleb128 .LEHB225-.LFB27444
	.uleb128 .LEHE225-.LEHB225
	.uleb128 .L836-.LFB27444
	.uleb128 0
	.uleb128 .LEHB226-.LFB27444
	.uleb128 .LEHE226-.LEHB226
	.uleb128 .L833-.LFB27444
	.uleb128 0
	.uleb128 .LEHB227-.LFB27444
	.uleb128 .LEHE227-.LEHB227
	.uleb128 .L837-.LFB27444
	.uleb128 0
	.uleb128 .LEHB228-.LFB27444
	.uleb128 .LEHE228-.LEHB228
	.uleb128 .L833-.LFB27444
	.uleb128 0
	.uleb128 .LEHB229-.LFB27444
	.uleb128 .LEHE229-.LEHB229
	.uleb128 .L838-.LFB27444
	.uleb128 0
	.uleb128 .LEHB230-.LFB27444
	.uleb128 .LEHE230-.LEHB230
	.uleb128 .L833-.LFB27444
	.uleb128 0
	.uleb128 .LEHB231-.LFB27444
	.uleb128 .LEHE231-.LEHB231
	.uleb128 .L839-.LFB27444
	.uleb128 0
	.uleb128 .LEHB232-.LFB27444
	.uleb128 .LEHE232-.LEHB232
	.uleb128 .L833-.LFB27444
	.uleb128 0
	.uleb128 .LEHB233-.LFB27444
	.uleb128 .LEHE233-.LEHB233
	.uleb128 .L840-.LFB27444
	.uleb128 0
	.uleb128 .LEHB234-.LFB27444
	.uleb128 .LEHE234-.LEHB234
	.uleb128 .L833-.LFB27444
	.uleb128 0
	.uleb128 .LEHB235-.LFB27444
	.uleb128 .LEHE235-.LEHB235
	.uleb128 .L841-.LFB27444
	.uleb128 0
	.uleb128 .LEHB236-.LFB27444
	.uleb128 .LEHE236-.LEHB236
	.uleb128 .L833-.LFB27444
	.uleb128 0
	.uleb128 .LEHB237-.LFB27444
	.uleb128 .LEHE237-.LEHB237
	.uleb128 .L842-.LFB27444
	.uleb128 0
	.uleb128 .LEHB238-.LFB27444
	.uleb128 .LEHE238-.LEHB238
	.uleb128 .L843-.LFB27444
	.uleb128 0
	.uleb128 .LEHB239-.LFB27444
	.uleb128 .LEHE239-.LEHB239
	.uleb128 .L842-.LFB27444
	.uleb128 0
	.uleb128 .LEHB240-.LFB27444
	.uleb128 .LEHE240-.LEHB240
	.uleb128 0
	.uleb128 0
.LLSDACSE27444:
	.text
	.seh_endproc
	.section	.text$_ZN14QAtomicIntegerIiEC2Ei,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QAtomicIntegerIiEC2Ei
	.def	_ZN14QAtomicIntegerIiEC2Ei;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QAtomicIntegerIiEC2Ei
_ZN14QAtomicIntegerIiEC2Ei:
.LFB27556:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movq	%rax, %rcx
	call	_ZN19QBasicAtomicIntegerIiEC2Ei
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv
	.def	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv
_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv:
.LFB27908:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	cmpq	$0, 16(%rbp)
	je	.L848
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	addq	$8, %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	*%rdx
.L848:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE24_M_release_last_use_coldEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE24_M_release_last_use_coldEv
	.def	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE24_M_release_last_use_coldEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE24_M_release_last_use_coldEv
_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE24_M_release_last_use_coldEv:
.LFB27909:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE19_M_release_last_useEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN19QBasicAtomicIntegerIiE5derefEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN19QBasicAtomicIntegerIiE5derefEv
	.def	_ZN19QBasicAtomicIntegerIiE5derefEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN19QBasicAtomicIntegerIiE5derefEv
_ZN19QBasicAtomicIntegerIiE5derefEv:
.LFB27911:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QCharC1IDsLb1EEET_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QCharC1IDsLb1EEET_
	.def	_ZN5QCharC1IDsLb1EEET_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QCharC1IDsLb1EEET_
_ZN5QCharC1IDsLb1EEET_:
.LFB27950:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, %eax
	movw	%ax, 24(%rbp)
	movq	16(%rbp), %rax
	movzwl	24(%rbp), %edx
	movw	%dx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QCharC1I11QLatin1CharLb1EEET_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QCharC1I11QLatin1CharLb1EEET_
	.def	_ZN5QCharC1I11QLatin1CharLb1EEET_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QCharC1I11QLatin1CharLb1EEET_
_ZN5QCharC1I11QLatin1CharLb1EEET_:
.LFB27956:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movb	%dl, 24(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QLatin1CharcvDsEv
	movq	16(%rbp), %rdx
	movw	%ax, (%rdx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK19QBasicAtomicIntegerIiE11loadRelaxedEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK19QBasicAtomicIntegerIiE11loadRelaxedEv
	.def	_ZNK19QBasicAtomicIntegerIiE11loadRelaxedEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK19QBasicAtomicIntegerIiE11loadRelaxedEv
_ZNK19QBasicAtomicIntegerIiE11loadRelaxedEv:
.LFB27958:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN10QAtomicOpsIiE11loadRelaxedIiEET_RKSt6atomicIS2_E
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN19QBasicAtomicIntegerIiE10refRelaxedEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN19QBasicAtomicIntegerIiE10refRelaxedEv
	.def	_ZN19QBasicAtomicIntegerIiE10refRelaxedEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN19QBasicAtomicIntegerIiE10refRelaxedEv
_ZN19QBasicAtomicIntegerIiE10refRelaxedEv:
.LFB27960:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movl	$1, %edx
	movq	%rax, %rcx
	call	_ZN10QAtomicOpsIiE18fetchAndAddRelaxedIiEET_RSt6atomicIS2_EN19QAtomicAdditiveTypeIS2_E9AdditiveTE
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate19QFlagsStorageHelperIN10QArrayData11ArrayOptionELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate19QFlagsStorageHelperIN10QArrayData11ArrayOptionELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
	.def	_ZN9QtPrivate19QFlagsStorageHelperIN10QArrayData11ArrayOptionELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate19QFlagsStorageHelperIN10QArrayData11ArrayOptionELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
_ZN9QtPrivate19QFlagsStorageHelperIN10QArrayData11ArrayOptionELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj:
.LFB27964:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate13QFlagsStorageIN10QArrayData11ArrayOptionEEC2ESt10in_place_tj
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QFlagsIN10QArrayData11ArrayOptionEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QFlagsIN10QArrayData11ArrayOptionEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj
	.def	_ZN6QFlagsIN10QArrayData11ArrayOptionEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QFlagsIN10QArrayData11ArrayOptionEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj
_ZN6QFlagsIN10QArrayData11ArrayOptionEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj:
.LFB27967:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QFlagsStorageHelperIN10QArrayData11ArrayOptionELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK6QFlagsIN10QArrayData11ArrayOptionEEanES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK6QFlagsIN10QArrayData11ArrayOptionEEanES1_
	.def	_ZNK6QFlagsIN10QArrayData11ArrayOptionEEanES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK6QFlagsIN10QArrayData11ArrayOptionEEanES1_
_ZNK6QFlagsIN10QArrayData11ArrayOptionEEanES1_:
.LFB27961:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	(%rax), %eax
	andl	24(%rbp), %eax
	movl	%eax, %edx
	leaq	-4(%rbp), %rax
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN6QFlagsIN10QArrayData11ArrayOptionEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj
	movl	-4(%rbp), %eax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK6QFlagsIN10QArrayData11ArrayOptionEEcvjEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK6QFlagsIN10QArrayData11ArrayOptionEEcvjEv
	.def	_ZNK6QFlagsIN10QArrayData11ArrayOptionEEcvjEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK6QFlagsIN10QArrayData11ArrayOptionEEcvjEv
_ZNK6QFlagsIN10QArrayData11ArrayOptionEEcvjEv:
.LFB27968:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movl	(%rax), %eax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QFlagsIN10QArrayData11ArrayOptionEEC1ES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QFlagsIN10QArrayData11ArrayOptionEEC1ES1_
	.def	_ZN6QFlagsIN10QArrayData11ArrayOptionEEC1ES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QFlagsIN10QArrayData11ArrayOptionEEC1ES1_
_ZN6QFlagsIN10QArrayData11ArrayOptionEEC1ES1_:
.LFB27971:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QFlagsStorageHelperIN10QArrayData11ArrayOptionELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QByteArrayViewC1IcLb1EEEPKT_x,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QByteArrayViewC1IcLb1EEEPKT_x
	.def	_ZN14QByteArrayViewC1IcLb1EEEPKT_x;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QByteArrayViewC1IcLb1EEEPKT_x
_ZN14QByteArrayViewC1IcLb1EEEPKT_x:
.LFB28226:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	16(%rbp), %rax
	movq	32(%rbp), %rdx
	movq	%rdx, (%rax)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QByteArrayView10castHelperEPKc
	movq	16(%rbp), %rdx
	movq	%rax, 8(%rdx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z4qMaxIxERKT_S2_S2_,"x"
	.linkonce discard
	.globl	_Z4qMaxIxERKT_S2_S2_
	.def	_Z4qMaxIxERKT_S2_S2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z4qMaxIxERKT_S2_S2_
_Z4qMaxIxERKT_S2_S2_:
.LFB28251:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rdx
	movq	24(%rbp), %rax
	movq	(%rax), %rax
	cmpq	%rax, %rdx
	jge	.L866
	movq	24(%rbp), %rax
	jmp	.L868
.L866:
	movq	16(%rbp), %rax
.L868:
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z28qToByteArrayViewIgnoringNullI10QByteArrayLb1EE14QByteArrayViewRKT_,"x"
	.linkonce discard
	.globl	_Z28qToByteArrayViewIgnoringNullI10QByteArrayLb1EE14QByteArrayViewRKT_
	.def	_Z28qToByteArrayViewIgnoringNullI10QByteArrayLb1EE14QByteArrayViewRKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z28qToByteArrayViewIgnoringNullI10QByteArrayLb1EE14QByteArrayViewRKT_
_Z28qToByteArrayViewIgnoringNullI10QByteArrayLb1EE14QByteArrayViewRKT_:
.LFB28253:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK10QByteArray4sizeEv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK10QByteArray5beginEv
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rbx, %r8
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1IcLb1EEEPKT_x
	movq	32(%rbp), %rax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z4qMaxIxiEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_,"x"
	.linkonce discard
	.globl	_Z4qMaxIxiEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_
	.def	_Z4qMaxIxiEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z4qMaxIxiEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_
_Z4qMaxIxiEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_:
.LFB28254:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movl	(%rax), %eax
	cltq
	movq	%rax, -16(%rbp)
	movq	-8(%rbp), %rax
	cmpq	-16(%rbp), %rax
	jge	.L872
	movq	-16(%rbp), %rax
	jmp	.L874
.L872:
	movq	-8(%rbp), %rax
.L874:
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIR10QByteArrayEONSt16remove_referenceIT_E4typeEOS3_,"x"
	.linkonce discard
	.globl	_ZSt4moveIR10QByteArrayEONSt16remove_referenceIT_E4typeEOS3_
	.def	_ZSt4moveIR10QByteArrayEONSt16remove_referenceIT_E4typeEOS3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIR10QByteArrayEONSt16remove_referenceIT_E4typeEOS3_
_ZSt4moveIR10QByteArrayEONSt16remove_referenceIT_E4typeEOS3_:
.LFB28255:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIcEC1EOS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIcEC1EOS0_
	.def	_ZN17QArrayDataPointerIcEC1EOS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIcEC1EOS0_
_ZN17QArrayDataPointerIcEC1EOS0_:
.LFB28260:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	$0, -24(%rbp)
	movq	24(%rbp), %rax
	leaq	-24(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZSt8exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_
	movq	16(%rbp), %rdx
	movq	%rax, (%rdx)
	movq	$0, -16(%rbp)
	movq	24(%rbp), %rax
	leaq	8(%rax), %rcx
	leaq	-16(%rbp), %rax
	movq	%rax, %rdx
	call	_ZSt8exchangeIPcDnET_RS1_OT0_
	movq	16(%rbp), %rdx
	movq	%rax, 8(%rdx)
	movl	$0, -4(%rbp)
	movq	24(%rbp), %rax
	leaq	16(%rax), %rcx
	leaq	-4(%rbp), %rax
	movq	%rax, %rdx
	call	_ZSt8exchangeIxiET_RS0_OT0_
	movq	16(%rbp), %rdx
	movq	%rax, 16(%rdx)
	nop
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIcED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIcED1Ev
	.def	_ZN17QArrayDataPointerIcED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIcED1Ev
_ZN17QArrayDataPointerIcED1Ev:
.LFB28263:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIcE5derefEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L880
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIcEptEv
	movq	%rax, %rcx
	call	_ZN9QtPrivate12QPodArrayOpsIcE10destroyAllEv
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN15QTypedArrayDataIcE10deallocateEP10QArrayData
.L880:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerIcE4dataEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerIcE4dataEv
	.def	_ZNK17QArrayDataPointerIcE4dataEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerIcE4dataEv
_ZNK17QArrayDataPointerIcE4dataEv:
.LFB28264:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QByteArrayViewC1IPKcLb1EEERKT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QByteArrayViewC1IPKcLb1EEERKT_
	.def	_ZN14QByteArrayViewC1IPKcLb1EEERKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QByteArrayViewC1IPKcLb1EEERKT_
_ZN14QByteArrayViewC1IPKcLb1EEERKT_:
.LFB28267:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L884
	movq	24(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivateL19lengthHelperPointerIcEExPKT_
	movq	%rax, %rcx
	jmp	.L885
.L884:
	movl	$0, %ecx
.L885:
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1IcLb1EEEPKT_x
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QByteArrayViewC1I10QByteArrayLb1EEERKT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QByteArrayViewC1I10QByteArrayLb1EEERKT_
	.def	_ZN14QByteArrayViewC1I10QByteArrayLb1EEERKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QByteArrayViewC1I10QByteArrayLb1EEERKT_
_ZN14QByteArrayViewC1I10QByteArrayLb1EEERKT_:
.LFB28270:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK10QByteArray5beginEv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK10QByteArray4sizeEv
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rbx, %rdx
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1IcLb1EEEPKT_x
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIcEC1ERKS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIcEC1ERKS0_
	.def	_ZN17QArrayDataPointerIcEC1ERKS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIcEC1ERKS0_
_ZN17QArrayDataPointerIcEC1ERKS0_:
.LFB28277:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	24(%rbp), %rax
	movq	8(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	24(%rbp), %rax
	movq	16(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 16(%rax)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIcE3refEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN11QStringViewC1I5QCharLb1EEEPKT_x,"x"
	.linkonce discard
	.align 2
	.globl	_ZN11QStringViewC1I5QCharLb1EEEPKT_x
	.def	_ZN11QStringViewC1I5QCharLb1EEEPKT_x;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN11QStringViewC1I5QCharLb1EEEPKT_x
_ZN11QStringViewC1I5QCharLb1EEEPKT_x:
.LFB28309:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	16(%rbp), %rax
	movq	32(%rbp), %rdx
	movq	%rdx, (%rax)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN11QStringView10castHelperI5QCharEEPKDsPKT_
	movq	16(%rbp), %rdx
	movq	%rax, 8(%rdx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN9QtPrivateL19lengthHelperPointerIcEExPKT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL19lengthHelperPointerIcEExPKT_
_ZN9QtPrivateL19lengthHelperPointerIcEExPKT_:
.LFB28316:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	$0, -8(%rbp)
	cmpq	$0, 16(%rbp)
	jne	.L892
	movq	-8(%rbp), %rax
	jmp	.L891
.L893:
	addq	$1, -8(%rbp)
.L892:
	movq	-8(%rbp), %rdx
	movq	16(%rbp), %rax
	addq	%rdx, %rax
	movzbl	(%rax), %eax
	testb	%al, %al
	jne	.L893
	movq	-8(%rbp), %rax
.L891:
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate21lengthHelperContainerI11QStringViewEExRKT_,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate21lengthHelperContainerI11QStringViewEExRKT_
	.def	_ZN9QtPrivate21lengthHelperContainerI11QStringViewEExRKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate21lengthHelperContainerI11QStringViewEExRKT_
_ZN9QtPrivate21lengthHelperContainerI11QStringViewEExRKT_:
.LFB28322:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK11QStringView4sizeEv
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QAnyStringViewC1I5QCharLb1EEEPKT_x,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QAnyStringViewC1I5QCharLb1EEEPKT_x
	.def	_ZN14QAnyStringViewC1I5QCharLb1EEEPKT_x;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QAnyStringViewC1I5QCharLb1EEEPKT_x
_ZN14QAnyStringViewC1I5QCharLb1EEEPKT_x:
.LFB28325:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, (%rax)
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringView10encodeTypeI5QCharEEyPKT_x
	movq	16(%rbp), %rdx
	movq	%rax, 8(%rdx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN11QStringViewC1I7QStringLb1EEERKT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN11QStringViewC1I7QStringLb1EEERKT_
	.def	_ZN11QStringViewC1I7QStringLb1EEERKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN11QStringViewC1I7QStringLb1EEERKT_
_ZN11QStringViewC1I7QStringLb1EEERKT_:
.LFB28337:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString5beginEv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString4sizeEv
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rbx, %rdx
	movq	%rax, %rcx
	call	_ZN11QStringViewC1I5QCharLb1EEEPKT_x
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_,"x"
	.linkonce discard
	.globl	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	.def	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_:
.LFB28338:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIDsEC1EOS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsEC1EOS0_
	.def	_ZN17QArrayDataPointerIDsEC1EOS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsEC1EOS0_
_ZN17QArrayDataPointerIDsEC1EOS0_:
.LFB28343:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	$0, -24(%rbp)
	movq	24(%rbp), %rax
	leaq	-24(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
	movq	16(%rbp), %rdx
	movq	%rax, (%rdx)
	movq	$0, -16(%rbp)
	movq	24(%rbp), %rax
	leaq	8(%rax), %rcx
	leaq	-16(%rbp), %rax
	movq	%rax, %rdx
	call	_ZSt8exchangeIPDsDnET_RS1_OT0_
	movq	16(%rbp), %rdx
	movq	%rax, 8(%rdx)
	movl	$0, -4(%rbp)
	movq	24(%rbp), %rax
	leaq	16(%rax), %rcx
	leaq	-4(%rbp), %rax
	movq	%rax, %rdx
	call	_ZSt8exchangeIxiET_RS0_OT0_
	movq	16(%rbp), %rdx
	movq	%rax, 16(%rdx)
	nop
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIDsED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsED1Ev
	.def	_ZN17QArrayDataPointerIDsED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsED1Ev
_ZN17QArrayDataPointerIDsED1Ev:
.LFB28346:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsE5derefEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L904
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEptEv
	movq	%rax, %rcx
	call	_ZN9QtPrivate12QPodArrayOpsIDsE10destroyAllEv
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN15QTypedArrayDataIDsE10deallocateEP10QArrayData
.L904:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QString8fromUtf8IvEES_RK10QByteArray,"x"
	.linkonce discard
	.globl	_ZN7QString8fromUtf8IvEES_RK10QByteArray
	.def	_ZN7QString8fromUtf8IvEES_RK10QByteArray;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QString8fromUtf8IvEES_RK10QByteArray
_ZN7QString8fromUtf8IvEES_RK10QByteArray:
.LFB28357:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1I10QByteArrayLb1EEERKT_
	movq	16(%rbp), %rcx
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	leaq	-32(%rbp), %rax
	movq	%rax, %rdx
	movq	__imp__ZN7QString8fromUtf8E14QByteArrayView(%rip), %rax
	call	*%rax
	movq	16(%rbp), %rax
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_,"x"
	.linkonce discard
	.globl	_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_
	.def	_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_
_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_:
.LFB28371:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QAnyStringViewC1IcLb1EEEPKT_x,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QAnyStringViewC1IcLb1EEEPKT_x
	.def	_ZN14QAnyStringViewC1IcLb1EEEPKT_x;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QAnyStringViewC1IcLb1EEEPKT_x
_ZN14QAnyStringViewC1IcLb1EEEPKT_x:
.LFB28376:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, (%rax)
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringView10encodeTypeIcEEyPKT_x
	movq	16(%rbp), %rdx
	movq	%rax, 8(%rdx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerIDsE4dataEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerIDsE4dataEv
	.def	_ZNK17QArrayDataPointerIDsE4dataEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerIDsE4dataEv
_ZNK17QArrayDataPointerIDsE4dataEv:
.LFB28377:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIDsEC1ERKS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsEC1ERKS0_
	.def	_ZN17QArrayDataPointerIDsEC1ERKS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsEC1ERKS0_
_ZN17QArrayDataPointerIDsEC1ERKS0_:
.LFB28383:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	24(%rbp), %rax
	movq	8(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	24(%rbp), %rax
	movq	16(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 16(%rax)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsE3refEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z25qToStringViewIgnoringNullI7QStringLb1EE11QStringViewRKT_,"x"
	.linkonce discard
	.globl	_Z25qToStringViewIgnoringNullI7QStringLb1EE11QStringViewRKT_
	.def	_Z25qToStringViewIgnoringNullI7QStringLb1EE11QStringViewRKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z25qToStringViewIgnoringNullI7QStringLb1EE11QStringViewRKT_
_Z25qToStringViewIgnoringNullI7QStringLb1EE11QStringViewRKT_:
.LFB28385:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString4sizeEv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK7QString5beginEv
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rbx, %r8
	movq	%rax, %rcx
	call	_ZN11QStringViewC1I5QCharLb1EEEPKT_x
	movq	32(%rbp), %rax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	.def	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx:
.LFB28427:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	movq	32(%rbp), %rdx
	movq	%rdx, 8(%rax)
	movq	16(%rbp), %rax
	movq	40(%rbp), %rdx
	movq	%rdx, 16(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringED1Ev
	.def	_ZN17QArrayDataPointerI7QStringED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringED1Ev
_ZN17QArrayDataPointerI7QStringED1Ev:
.LFB28481:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5derefEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L918
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEptEv
	movq	%rax, %rcx
	call	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10destroyAllEv
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN15QTypedArrayDataI7QStringE10deallocateEP10QArrayData
.L918:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA28481:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE28481-.LLSDACSB28481
.LLSDACSB28481:
.LLSDACSE28481:
	.section	.text$_ZN17QArrayDataPointerI7QStringED1Ev,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZSt8exchangeIPN6QDebug6StreamEDnET_RS3_OT0_,"x"
	.linkonce discard
	.globl	_ZSt8exchangeIPN6QDebug6StreamEDnET_RS3_OT0_
	.def	_ZSt8exchangeIPN6QDebug6StreamEDnET_RS3_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8exchangeIPN6QDebug6StreamEDnET_RS3_OT0_
_ZSt8exchangeIPN6QDebug6StreamEDnET_RS3_OT0_:
.LFB28711:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt10__exchangeIPN6QDebug6StreamEDnET_RS3_OT0_
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIR6QDebugEONSt16remove_referenceIT_E4typeEOS3_,"x"
	.linkonce discard
	.globl	_ZSt4moveIR6QDebugEONSt16remove_referenceIT_E4typeEOS3_
	.def	_ZSt4moveIR6QDebugEONSt16remove_referenceIT_E4typeEOS3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIR6QDebugEONSt16remove_referenceIT_E4typeEOS3_
_ZSt4moveIR6QDebugEONSt16remove_referenceIT_E4typeEOS3_:
.LFB28712:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIR8QVariantEONSt16remove_referenceIT_E4typeEOS3_,"x"
	.linkonce discard
	.globl	_ZSt4moveIR8QVariantEONSt16remove_referenceIT_E4typeEOS3_
	.def	_ZSt4moveIR8QVariantEONSt16remove_referenceIT_E4typeEOS3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIR8QVariantEONSt16remove_referenceIT_E4typeEOS3_
_ZSt4moveIR8QVariantEONSt16remove_referenceIT_E4typeEOS3_:
.LFB28718:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_,"x"
	.linkonce discard
	.globl	_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_
	.def	_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_
_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_:
.LFB28798:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_
	movq	(%rax), %rdx
	movq	24(%rbp), %rax
	movq	%rdx, (%rax)
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QByteArrayViewC1ILy15EEERAT__Kc,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QByteArrayViewC1ILy15EEERAT__Kc
	.def	_ZN14QByteArrayViewC1ILy15EEERAT__Kc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QByteArrayViewC1ILy15EEERAT__Kc
_ZN14QByteArrayViewC1ILy15EEERAT__Kc:
.LFB28803:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movl	$15, %edx
	movq	%rax, %rcx
	call	_ZN14QByteArrayView21lengthHelperCharArrayEPKcy
	movq	%rax, %rcx
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1IcLb1EEEPKT_x
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chrono8durationIxSt5ratioILx1ELx1000EEEC1IivEERKT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000EEEC1IivEERKT_
	.def	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000EEEC1IivEERKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000EEEC1IivEERKT_
_ZNSt6chrono8durationIxSt5ratioILx1ELx1000EEEC1IivEERKT_:
.LFB28853:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movl	(%rax), %eax
	movslq	%eax, %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1000EEvEERKNS0_IT_T0_EE,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1000EEvEERKNS0_IT_T0_EE
	.def	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1000EEvEERKNS0_IT_T0_EE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1000EEvEERKNS0_IT_T0_EE
_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1000EEvEERKNS0_IT_T0_EE:
.LFB28856:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1000EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000000000EEE5countEv
	movq	16(%rbp), %rdx
	movq	%rax, (%rdx)
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1EEvEERKNS0_IT_T0_EE,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1EEvEERKNS0_IT_T0_EE
	.def	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1EEvEERKNS0_IT_T0_EE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1EEvEERKNS0_IT_T0_EE
_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxS1_ILx1ELx1EEvEERKNS0_IT_T0_EE:
.LFB28859:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000000000EEE5countEv
	movq	16(%rbp), %rdx
	movq	%rax, (%rdx)
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QByteArrayViewC1ILy18EEERAT__Kc,"x"
	.linkonce discard
	.align 2
	.globl	_ZN14QByteArrayViewC1ILy18EEERAT__Kc
	.def	_ZN14QByteArrayViewC1ILy18EEERAT__Kc;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QByteArrayViewC1ILy18EEERAT__Kc
_ZN14QByteArrayViewC1ILy18EEERAT__Kc:
.LFB29022:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movl	$18, %edx
	movq	%rax, %rcx
	call	_ZN14QByteArrayView21lengthHelperCharArrayEPKcy
	movq	%rax, %rcx
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN14QByteArrayViewC1IcLb1EEEPKT_x
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK5QListI7QStringE5beginEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK5QListI7QStringE5beginEv
	.def	_ZNK5QListI7QStringE5beginEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK5QListI7QStringE5beginEv
_ZNK5QListI7QStringE5beginEv:
.LFB29192:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringEptEv
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE10constBeginEv
	movq	%rax, %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE14const_iteratorC1EPKS0_
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK5QListI7QStringE3endEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK5QListI7QStringE3endEv
	.def	_ZNK5QListI7QStringE3endEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK5QListI7QStringE3endEv
_ZNK5QListI7QStringE3endEv:
.LFB29193:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringEptEv
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE8constEndEv
	movq	%rax, %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE14const_iteratorC1EPKS0_
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK5QListI7QStringE14const_iteratorneES2_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK5QListI7QStringE14const_iteratorneES2_
	.def	_ZNK5QListI7QStringE14const_iteratorneES2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK5QListI7QStringE14const_iteratorneES2_
_ZNK5QListI7QStringE14const_iteratorneES2_:
.LFB29194:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rdx
	movq	24(%rbp), %rax
	cmpq	%rax, %rdx
	setne	%al
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringE14const_iteratorppEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringE14const_iteratorppEv
	.def	_ZN5QListI7QStringE14const_iteratorppEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringE14const_iteratorppEv
_ZN5QListI7QStringE14const_iteratorppEv:
.LFB29195:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	leaq	24(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK5QListI7QStringE14const_iteratordeEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK5QListI7QStringE14const_iteratordeEv
	.def	_ZNK5QListI7QStringE14const_iteratordeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK5QListI7QStringE14const_iteratordeEv
_ZNK5QListI7QStringE14const_iteratordeEv:
.LFB29196:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringE6appendERKS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringE6appendERKS0_
	.def	_ZN5QListI7QStringE6appendERKS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringE6appendERKS0_
_ZN5QListI7QStringE6appendERKS0_:
.LFB29197:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE11emplaceBackIJRKS0_EEERS0_DpOT_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev
	.def	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev
_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev:
.LFB29277:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L944
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv
.L944:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate19QFlagsStorageHelperIN4QDir6FilterELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate19QFlagsStorageHelperIN4QDir6FilterELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti
	.def	_ZN9QtPrivate19QFlagsStorageHelperIN4QDir6FilterELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate19QFlagsStorageHelperIN4QDir6FilterELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti
_ZN9QtPrivate19QFlagsStorageHelperIN4QDir6FilterELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti:
.LFB29381:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate13QFlagsStorageIN4QDir6FilterEEC2ESt10in_place_ti
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QFlagsIN4QDir6FilterEEC1ES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QFlagsIN4QDir6FilterEEC1ES1_
	.def	_ZN6QFlagsIN4QDir6FilterEEC1ES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QFlagsIN4QDir6FilterEEC1ES1_
_ZN6QFlagsIN4QDir6FilterEEC1ES1_:
.LFB29384:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QFlagsStorageHelperIN4QDir6FilterELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate19QFlagsStorageHelperIN4QDir8SortFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate19QFlagsStorageHelperIN4QDir8SortFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti
	.def	_ZN9QtPrivate19QFlagsStorageHelperIN4QDir8SortFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate19QFlagsStorageHelperIN4QDir8SortFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti
_ZN9QtPrivate19QFlagsStorageHelperIN4QDir8SortFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti:
.LFB29393:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate13QFlagsStorageIN4QDir8SortFlagEEC2ESt10in_place_ti
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QFlagsIN4QDir8SortFlagEEC1ES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QFlagsIN4QDir8SortFlagEEC1ES1_
	.def	_ZN6QFlagsIN4QDir8SortFlagEEC1ES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QFlagsIN4QDir8SortFlagEEC1ES1_
_ZN6QFlagsIN4QDir8SortFlagEEC1ES1_:
.LFB29396:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QFlagsStorageHelperIN4QDir8SortFlagELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_ti
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt14_Function_baseC2Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt14_Function_baseC2Ev
	.def	_ZNSt14_Function_baseC2Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_baseC2Ev
_ZNSt14_Function_baseC2Ev:
.LFB29554:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	movq	$0, 8(%rax)
	movq	16(%rbp), %rax
	movq	$0, 16(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv
	.def	_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv
_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv:
.LFB29760:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QMetaType8fromTypeI8QVariantEES_v,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QMetaType8fromTypeI8QVariantEES_v
	.def	_ZN9QMetaType8fromTypeI8QVariantEES_v;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QMetaType8fromTypeI8QVariantEES_v
_ZN9QMetaType8fromTypeI8QVariantEES_v:
.LFB29761:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	call	_ZN9QtPrivateL30checkTypeIsSuitableForMetaTypeI8QVariantEEbv
	call	_ZN9QtPrivate25qMetaTypeInterfaceForTypeI8QVariantEEPKNS_18QMetaTypeInterfaceEv
	movq	%rax, %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QMetaTypeC1EPKN9QtPrivate18QMetaTypeInterfaceE
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate19AssociativeIterator3keyEvEUlPvE_EE8QVariant9QMetaTypeT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate19AssociativeIterator3keyEvEUlPvE_EE8QVariant9QMetaTypeT_
_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate19AssociativeIterator3keyEvEUlPvE_EE8QVariant9QMetaTypeT_:
.LFB29895:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB241:
	call	*%rax
.LEHE241:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB242:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L955
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L956
.L955:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L956:
	movq	-8(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZNK22QtMetaContainerPrivate19AssociativeIterator3keyEvENKUlPvE_clES1_
.LEHE242:
	jmp	.L960
.L959:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB243:
	call	_Unwind_Resume
.LEHE243:
.L960:
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA29895:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE29895-.LLSDACSB29895
.LLSDACSB29895:
	.uleb128 .LEHB241-.LFB29895
	.uleb128 .LEHE241-.LEHB241
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB242-.LFB29895
	.uleb128 .LEHE242-.LEHB242
	.uleb128 .L959-.LFB29895
	.uleb128 0
	.uleb128 .LEHB243-.LFB29895
	.uleb128 .LEHE243-.LEHB243
	.uleb128 0
	.uleb128 0
.LLSDACSE29895:
	.text
	.seh_endproc
	.def	_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate24AssociativeConstIterator3keyEvEUlPvE_EE8QVariant9QMetaTypeT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate24AssociativeConstIterator3keyEvEUlPvE_EE8QVariant9QMetaTypeT_
_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate24AssociativeConstIterator3keyEvEUlPvE_EE8QVariant9QMetaTypeT_:
.LFB29908:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB244:
	call	*%rax
.LEHE244:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB245:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L962
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L963
.L962:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L963:
	movq	-8(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZNK22QtMetaContainerPrivate24AssociativeConstIterator3keyEvENKUlPvE_clES1_
.LEHE245:
	jmp	.L967
.L966:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB246:
	call	_Unwind_Resume
.LEHE246:
.L967:
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA29908:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE29908-.LLSDACSB29908
.LLSDACSB29908:
	.uleb128 .LEHB244-.LFB29908
	.uleb128 .LEHE244-.LEHB244
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB245-.LFB29908
	.uleb128 .LEHE245-.LEHB245
	.uleb128 .L966-.LFB29908
	.uleb128 0
	.uleb128 .LEHB246-.LFB29908
	.uleb128 .LEHE246-.LEHB246
	.uleb128 0
	.uleb128 0
.LLSDACSE29908:
	.text
	.seh_endproc
	.section	.text$_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE_clES7_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
	.def	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE_clES7_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE_clES7_:
.LFB29919:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNK16QMetaAssociation21mappedAtConstIteratorEPKvPv
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_
	.def	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_
_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_:
.LFB29920:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNK16QMetaAssociation18keyAtConstIteratorEPKvPv
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
	.def	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_:
.LFB29922:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNK16QMetaAssociation21mappedAtConstIteratorEPKvPv
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_
	.def	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_
_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_:
.LFB29923:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK13QBaseIteratorI16QMetaAssociationE13constIteratorEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNK16QMetaAssociation18keyAtConstIteratorEPKvPv
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK9QIterableI16QMetaAssociationE13constIterableEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK9QIterableI16QMetaAssociationE13constIterableEv
	.def	_ZNK9QIterableI16QMetaAssociationE13constIterableEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK9QIterableI16QMetaAssociationE13constIterableEv
_ZNK9QIterableI16QMetaAssociationE13constIterableEv:
.LFB29940:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZNK9QtPrivate23QConstPreservingPointerIvtE12constPointerEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate11Association5valueERK8QVariantEUlPvE_EES3_9QMetaTypeT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate11Association5valueERK8QVariantEUlPvE_EES3_9QMetaTypeT_
_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate11Association5valueERK8QVariantEUlPvE_EES3_9QMetaTypeT_:
.LFB29948:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB247:
	call	*%rax
.LEHE247:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB248:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L975
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L976
.L975:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L976:
	movq	-8(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZZNK22QtMetaContainerPrivate11Association5valueERK8QVariantENKUlPvE_clES4_
.LEHE248:
	jmp	.L980
.L979:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB249:
	call	_Unwind_Resume
.LEHE249:
.L980:
	movq	32(%rbp), %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA29948:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE29948-.LLSDACSB29948
.LLSDACSB29948:
	.uleb128 .LEHB247-.LFB29948
	.uleb128 .LEHE247-.LEHB247
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB248-.LFB29948
	.uleb128 .LEHE248-.LEHB248
	.uleb128 .L979-.LFB29948
	.uleb128 0
	.uleb128 .LEHB249-.LFB29948
	.uleb128 .LEHE249-.LEHB249
	.uleb128 0
	.uleb128 0
.LLSDACSE29948:
	.text
	.seh_endproc
	.section	.text$_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate18SequentialIteratorEEE8QVariantRKT_ENKUlPvE_clES7_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate18SequentialIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
	.def	_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate18SequentialIteratorEEE8QVariantRKT_ENKUlPvE_clES7_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate18SequentialIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate18SequentialIteratorEEE8QVariantRKT_ENKUlPvE_clES7_:
.LFB29986:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK13QBaseIteratorI13QMetaSequenceE13constIteratorEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZNK13QMetaSequence20valueAtConstIteratorEPKvPv(%rip), %rax
	call	*%rax
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate23SequentialConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate23SequentialConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
	.def	_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate23SequentialConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate23SequentialConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate23SequentialConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_:
.LFB29990:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK13QBaseIteratorI13QMetaSequenceE13constIteratorEv
	movq	40(%rbp), %rdx
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZNK13QMetaSequence20valueAtConstIteratorEPKvPv(%rip), %rax
	call	*%rax
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK9QIterableI13QMetaSequenceE13constIterableEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK9QIterableI13QMetaSequenceE13constIterableEv
	.def	_ZNK9QIterableI13QMetaSequenceE13constIterableEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK9QIterableI13QMetaSequenceE13constIterableEv
_ZNK9QIterableI13QMetaSequenceE13constIterableEv:
.LFB30022:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZNK9QtPrivate23QConstPreservingPointerIvtE12constPointerEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK9QtPrivate23QConstPreservingPointerIvtE12constPointerEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK9QtPrivate23QConstPreservingPointerIvtE12constPointerEv
	.def	_ZNK9QtPrivate23QConstPreservingPointerIvtE12constPointerEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK9QtPrivate23QConstPreservingPointerIvtE12constPointerEv
_ZNK9QtPrivate23QConstPreservingPointerIvtE12constPointerEv:
.LFB30023:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE4dataEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate8Sequence2atExEUlPvE_EE8QVariant9QMetaTypeT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate8Sequence2atExEUlPvE_EE8QVariant9QMetaTypeT_
_ZN17QtIterablePrivateL15retrieveElementIZNK22QtMetaContainerPrivate8Sequence2atExEUlPvE_EE8QVariant9QMetaTypeT_:
.LFB30024:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB250:
	call	*%rax
.LEHE250:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB251:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L988
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L989
.L988:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L989:
	movq	-8(%rbp), %rax
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZZNK22QtMetaContainerPrivate8Sequence2atExENKUlPvE_clES1_
.LEHE251:
	jmp	.L993
.L992:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB252:
	call	_Unwind_Resume
.LEHE252:
.L993:
	movq	32(%rbp), %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA30024:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE30024-.LLSDACSB30024
.LLSDACSB30024:
	.uleb128 .LEHB250-.LFB30024
	.uleb128 .LEHE250-.LEHB250
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB251-.LFB30024
	.uleb128 .LEHE251-.LEHB251
	.uleb128 .L992-.LFB30024
	.uleb128 0
	.uleb128 .LEHB252-.LFB30024
	.uleb128 .LEHE252-.LEHB252
	.uleb128 0
	.uleb128 0
.LLSDACSE30024:
	.text
	.seh_endproc
	.section	.text$_ZNK13QBaseIteratorI13QMetaSequenceE13constIteratorEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK13QBaseIteratorI13QMetaSequenceE13constIteratorEv
	.def	_ZNK13QBaseIteratorI13QMetaSequenceE13constIteratorEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK13QBaseIteratorI13QMetaSequenceE13constIteratorEv
_ZNK13QBaseIteratorI13QMetaSequenceE13constIteratorEv:
.LFB30103:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z4qMaxIixEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_,"x"
	.linkonce discard
	.globl	_Z4qMaxIixEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_
	.def	_Z4qMaxIixEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z4qMaxIixEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_
_Z4qMaxIixEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_:
.LFB30154:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	(%rax), %eax
	cltq
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -16(%rbp)
	movq	-8(%rbp), %rax
	cmpq	-16(%rbp), %rax
	jge	.L997
	movq	-16(%rbp), %rax
	jmp	.L999
.L997:
	movq	-8(%rbp), %rax
.L999:
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate19QFlagsStorageHelperIN13AppMessageBox14StandardButtonELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate19QFlagsStorageHelperIN13AppMessageBox14StandardButtonELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
	.def	_ZN9QtPrivate19QFlagsStorageHelperIN13AppMessageBox14StandardButtonELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate19QFlagsStorageHelperIN13AppMessageBox14StandardButtonELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
_ZN9QtPrivate19QFlagsStorageHelperIN13AppMessageBox14StandardButtonELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj:
.LFB30187:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate13QFlagsStorageIN13AppMessageBox14StandardButtonEEC2ESt10in_place_tj
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QFlagsIN13AppMessageBox14StandardButtonEEC1ES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QFlagsIN13AppMessageBox14StandardButtonEEC1ES1_
	.def	_ZN6QFlagsIN13AppMessageBox14StandardButtonEEC1ES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QFlagsIN13AppMessageBox14StandardButtonEEC1ES1_
_ZN6QFlagsIN13AppMessageBox14StandardButtonEEC1ES1_:
.LFB30190:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QFlagsStorageHelperIN13AppMessageBox14StandardButtonELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QFlagsIN13AppMessageBox14StandardButtonEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QFlagsIN13AppMessageBox14StandardButtonEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj
	.def	_ZN6QFlagsIN13AppMessageBox14StandardButtonEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QFlagsIN13AppMessageBox14StandardButtonEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj
_ZN6QFlagsIN13AppMessageBox14StandardButtonEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj:
.LFB30194:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate19QFlagsStorageHelperIN13AppMessageBox14StandardButtonELi4EECI2NS_13QFlagsStorageIS2_EEESt10in_place_tj
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK6QFlagsIN13AppMessageBox14StandardButtonEEorES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK6QFlagsIN13AppMessageBox14StandardButtonEEorES1_
	.def	_ZNK6QFlagsIN13AppMessageBox14StandardButtonEEorES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK6QFlagsIN13AppMessageBox14StandardButtonEEorES1_
_ZNK6QFlagsIN13AppMessageBox14StandardButtonEEorES1_:
.LFB30191:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	(%rax), %eax
	orl	24(%rbp), %eax
	movl	%eax, %edx
	leaq	-4(%rbp), %rax
	movl	%edx, %r8d
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZN6QFlagsIN13AppMessageBox14StandardButtonEECI1N9QtPrivate13QFlagsStorageIS1_EEESt10in_place_tj
	movl	-4(%rbp), %eax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString3argIJS_S_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS7_14QAnyStringViewEEEEES_E4typeEDpOS7_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString3argIJS_S_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS7_14QAnyStringViewEEEEES_E4typeEDpOS7_
	.def	_ZNK7QString3argIJS_S_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS7_14QAnyStringViewEEEEES_E4typeEDpOS7_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString3argIJS_S_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS7_14QAnyStringViewEEEEES_E4typeEDpOS7_
_ZNK7QString3argIJS_S_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS7_14QAnyStringViewEEEEES_E4typeEDpOS7_:
.LFB30237:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$248, %rsp
	.seh_stackalloc	248
	leaq	240(%rsp), %rbp
	.seh_setframe	%rbp, 240
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	leaq	-144(%rbp), %rax
	movq	40(%rbp), %rdx
	movq	%rax, %rcx
	call	_Z25qToStringViewIgnoringNullI7QStringLb1EE11QStringViewRKT_
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rbx
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, -8(%rbp)
	movq	%rbx, -16(%rbp)
	movq	32(%rbp), %rbx
	movq	-16(%rbp), %rdx
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1ERK7QString
	leaq	-48(%rbp), %rcx
	movq	-64(%rbp), %rax
	movq	-56(%rbp), %rdx
	movq	%rax, -208(%rbp)
	movq	%rdx, -200(%rbp)
	leaq	-208(%rbp), %rax
	movq	%rax, %rdx
	call	_ZN9QtPrivate16qStringLikeToArgE14QAnyStringView
	movq	-8(%rbp), %rdx
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1ERK7QString
	leaq	-96(%rbp), %rcx
	movq	-112(%rbp), %rax
	movq	-104(%rbp), %rdx
	movq	%rax, -208(%rbp)
	movq	%rdx, -200(%rbp)
	leaq	-208(%rbp), %rax
	movq	%rax, %rdx
	call	_ZN9QtPrivate16qStringLikeToArgE14QAnyStringView
	movq	-144(%rbp), %rax
	movq	-136(%rbp), %rdx
	movq	%rax, -208(%rbp)
	movq	%rdx, -200(%rbp)
	leaq	-208(%rbp), %rdx
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1E11QStringView
	movq	-128(%rbp), %rax
	movq	-120(%rbp), %rdx
	movq	%rax, -160(%rbp)
	movq	%rdx, -152(%rbp)
	pxor	%xmm0, %xmm0
	movaps	%xmm0, -192(%rbp)
	movq	%xmm0, -176(%rbp)
	leaq	-96(%rbp), %rax
	movq	%rax, -192(%rbp)
	leaq	-48(%rbp), %rax
	movq	%rax, -184(%rbp)
	movq	-160(%rbp), %rax
	movq	-152(%rbp), %rdx
	movq	%rax, -208(%rbp)
	movq	%rdx, -200(%rbp)
	leaq	-192(%rbp), %rdx
	leaq	-208(%rbp), %rax
	movq	%rdx, %r9
	movl	$2, %r8d
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZN9QtPrivate12argToQStringE14QAnyStringViewyPPKNS_7ArgBaseE(%rip), %rax
	call	*%rax
	nop
	nop
	movq	32(%rbp), %rax
	addq	$248, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString3argIJS_RKS_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS9_14QAnyStringViewEEEEES_E4typeEDpOS9_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString3argIJS_RKS_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS9_14QAnyStringViewEEEEES_E4typeEDpOS9_
	.def	_ZNK7QString3argIJS_RKS_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS9_14QAnyStringViewEEEEES_E4typeEDpOS9_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString3argIJS_RKS_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS9_14QAnyStringViewEEEEES_E4typeEDpOS9_
_ZNK7QString3argIJS_RKS_EEENSt9enable_ifIXaagesZT_Li2E13conjunction_vIDpSt11conjunctionIJSt8negationIN9QtPrivate21treat_as_integral_argINSt9remove_cvIT_E4typeEEEESt14is_convertibleIS9_14QAnyStringViewEEEEES_E4typeEDpOS9_:
.LFB30241:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$248, %rsp
	.seh_stackalloc	248
	leaq	240(%rsp), %rbp
	.seh_setframe	%rbp, 240
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	leaq	-144(%rbp), %rax
	movq	40(%rbp), %rdx
	movq	%rax, %rcx
	call	_Z25qToStringViewIgnoringNullI7QStringLb1EE11QStringViewRKT_
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rbx
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, -8(%rbp)
	movq	%rbx, -16(%rbp)
	movq	32(%rbp), %rbx
	movq	-16(%rbp), %rdx
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1ERK7QString
	leaq	-48(%rbp), %rcx
	movq	-64(%rbp), %rax
	movq	-56(%rbp), %rdx
	movq	%rax, -208(%rbp)
	movq	%rdx, -200(%rbp)
	leaq	-208(%rbp), %rax
	movq	%rax, %rdx
	call	_ZN9QtPrivate16qStringLikeToArgE14QAnyStringView
	movq	-8(%rbp), %rdx
	leaq	-112(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1ERK7QString
	leaq	-96(%rbp), %rcx
	movq	-112(%rbp), %rax
	movq	-104(%rbp), %rdx
	movq	%rax, -208(%rbp)
	movq	%rdx, -200(%rbp)
	leaq	-208(%rbp), %rax
	movq	%rax, %rdx
	call	_ZN9QtPrivate16qStringLikeToArgE14QAnyStringView
	movq	-144(%rbp), %rax
	movq	-136(%rbp), %rdx
	movq	%rax, -208(%rbp)
	movq	%rdx, -200(%rbp)
	leaq	-208(%rbp), %rdx
	leaq	-128(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1E11QStringView
	movq	-128(%rbp), %rax
	movq	-120(%rbp), %rdx
	movq	%rax, -160(%rbp)
	movq	%rdx, -152(%rbp)
	pxor	%xmm0, %xmm0
	movaps	%xmm0, -192(%rbp)
	movq	%xmm0, -176(%rbp)
	leaq	-96(%rbp), %rax
	movq	%rax, -192(%rbp)
	leaq	-48(%rbp), %rax
	movq	%rax, -184(%rbp)
	movq	-160(%rbp), %rax
	movq	-152(%rbp), %rdx
	movq	%rax, -208(%rbp)
	movq	%rdx, -200(%rbp)
	leaq	-192(%rbp), %rdx
	leaq	-208(%rbp), %rax
	movq	%rdx, %r9
	movl	$2, %r8d
	movq	%rax, %rdx
	movq	%rbx, %rcx
	movq	__imp__ZN9QtPrivate12argToQStringE14QAnyStringViewyPPKNS_7ArgBaseE(%rip), %rax
	call	*%rax
	nop
	nop
	movq	32(%rbp), %rax
	addq	$248, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt11make_sharedIbJbEESt10shared_ptrINSt9enable_ifIXntsrSt8is_arrayIT_E5valueES3_E4typeEEDpOT0_,"x"
	.linkonce discard
	.globl	_ZSt11make_sharedIbJbEESt10shared_ptrINSt9enable_ifIXntsrSt8is_arrayIT_E5valueES3_E4typeEEDpOT0_
	.def	_ZSt11make_sharedIbJbEESt10shared_ptrINSt9enable_ifIXntsrSt8is_arrayIT_E5valueES3_E4typeEEDpOT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt11make_sharedIbJbEESt10shared_ptrINSt9enable_ifIXntsrSt8is_arrayIT_E5valueES3_E4typeEEDpOT0_
_ZSt11make_sharedIbJbEESt10shared_ptrINSt9enable_ifIXntsrSt8is_arrayIT_E5valueES3_E4typeEEDpOT0_:
.LFB30242:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	leaq	-1(%rbp), %rax
	movq	%rax, %rcx
	movq	16(%rbp), %rax
	movq	%rdx, %r8
	movq	%rcx, %rdx
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbEC1ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_
	movq	16(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv
	.def	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv
_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv:
.LFB30243:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	call	_ZSt23__is_constant_evaluatedv
	testb	%al, %al
	je	.L1016
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EE6_M_getEv
	testq	%rax, %rax
	jne	.L1016
	movl	$1, %eax
	jmp	.L1017
.L1016:
	movl	$0, %eax
.L1017:
	testb	%al, %al
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EE6_M_getEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt8functionIFvvEEcvbEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt8functionIFvvEEcvbEv
	.def	_ZNKSt8functionIFvvEEcvbEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt8functionIFvvEEcvbEv
_ZNKSt8functionIFvvEEcvbEv:
.LFB30244:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt14_Function_base8_M_emptyEv
	xorl	$1, %eax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt8functionIFvvEEclEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt8functionIFvvEEclEv
	.def	_ZNKSt8functionIFvvEEclEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt8functionIFvvEEclEv
_ZNKSt8functionIFvvEEclEv:
.LFB30245:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt14_Function_base8_M_emptyEv
	testb	%al, %al
	je	.L1023
	call	_ZSt25__throw_bad_function_callv
.L1023:
	movq	16(%rbp), %rax
	movq	24(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	*%rdx
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_
	.def	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_
_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_:
.LFB30248:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1027
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE15_M_add_ref_copyEv
.L1027:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt8functionIFvvEEC1ERKS1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt8functionIFvvEEC1ERKS1_
	.def	_ZNSt8functionIFvvEEC1ERKS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt8functionIFvvEEC1ERKS1_
_ZNSt8functionIFvvEEC1ERKS1_:
.LFB30251:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	pxor	%xmm0, %xmm0
	movups	%xmm0, (%rax)
	movq	%xmm0, 16(%rax)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_baseC2Ev
	movq	32(%rbp), %rax
	movq	$0, 24(%rax)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt8functionIFvvEEcvbEv
	testb	%al, %al
	je	.L1032
	movq	40(%rbp), %rax
	movq	16(%rax), %r9
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$2, %r8d
	movq	%rax, %rcx
.LEHB253:
	call	*%r9
.LEHE253:
	movq	40(%rbp), %rax
	movq	24(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 24(%rax)
	movq	40(%rbp), %rax
	movq	16(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 16(%rax)
	jmp	.L1032
.L1031:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_baseD2Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB254:
	call	_Unwind_Resume
.LEHE254:
.L1032:
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA30251:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE30251-.LLSDACSB30251
.LLSDACSB30251:
	.uleb128 .LEHB253-.LFB30251
	.uleb128 .LEHE253-.LEHB253
	.uleb128 .L1031-.LFB30251
	.uleb128 0
	.uleb128 .LEHB254-.LFB30251
	.uleb128 .LEHE254-.LEHB254
	.uleb128 0
	.uleb128 0
.LLSDACSE30251:
	.section	.text$_ZNSt8functionIFvvEEC1ERKS1_,"x"
	.linkonce discard
	.seh_endproc
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E:
	.space 1
_ZSt13disjunction_vIJSt14is_convertibleIM16AnnouncementFeedFvbEPKcESt7is_sameIS3_11QMetaMethodES0_IZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_S5_ES7_ISI_S8_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM16AnnouncementFeedFvbEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESH_PKNSF_21ContextTypeForFunctorIT0_vE11ContextTypeEOSN_N2Qt14ConnectionTypeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM16AnnouncementFeedFvbEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESH_PKNSF_21ContextTypeForFunctorIT0_vE11ContextTypeEOSN_N2Qt14ConnectionTypeE
_ZN7QObject7connectIM16AnnouncementFeedFvbEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESH_PKNSF_21ContextTypeForFunctorIT0_vE11ContextTypeEOSN_N2Qt14ConnectionTypeE:
.LFB30252:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -48(%rbp)
	movq	%rdx, -40(%rbp)
	movq	%r9, 56(%rbp)
	movl	$1, -12(%rbp)
	movl	$1, -16(%rbp)
	movq	$0, -8(%rbp)
	cmpl	$2, 72(%rbp)
	je	.L1034
	cmpl	$3, 72(%rbp)
	jne	.L1035
.L1034:
	call	_ZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEv
	movq	%rax, -8(%rbp)
.L1035:
	movq	$0, -24(%rbp)
	movq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EOT_RNSt16remove_referenceIS9_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIM16AnnouncementFeedFvbEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSF_
	movq	%rax, %rcx
	movq	32(%rbp), %rax
	movq	56(%rbp), %r9
	leaq	-48(%rbp), %r10
	movq	40(%rbp), %rdx
	movq	.refptr._ZN16AnnouncementFeed16staticMetaObjectE(%rip), %r8
	movq	%r8, 64(%rsp)
	movq	-8(%rbp), %r8
	movq	%r8, 56(%rsp)
	movl	72(%rbp), %r8d
	movl	%r8d, 48(%rsp)
	movq	%rcx, 40(%rsp)
	movq	-24(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%r10, %r8
	movq	%rax, %rcx
	movq	__imp__ZN7QObject11connectImplEPKS_PPvS1_S3_PN9QtPrivate15QSlotObjectBaseEN2Qt14ConnectionTypeEPKiPK11QMetaObject(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSD_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSD_
_ZN6QTimer10singleShotIiZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSD_:
.LFB30255:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EOT_RNSt16remove_referenceIS9_E4typeE
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer14defaultTypeForEi
	movl	%eax, %edx
	movq	40(%rbp), %rcx
	movl	32(%rbp), %eax
	movq	%rbx, %r9
	movq	%rcx, %r8
	movl	%eax, %ecx
	call	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_PKcESt26is_member_function_pointerIS4_EEE:
	.space 1
	.text
	.def	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EEvT_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EEvT_OT0_
_ZN6QTimer10singleShotIiZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EEvT_OT0_:
.LFB30256:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer14defaultTypeForEi
	movl	%eax, %edx
	movl	32(%rbp), %eax
	movq	%rbx, %r9
	movl	$0, %r8d
	movl	%eax, %ecx
	call	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK7QString3argIS_Lb1EEES_RKT_i5QChar,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK7QString3argIS_Lb1EEES_RKT_i5QChar
	.def	_ZNK7QString3argIS_Lb1EEES_RKT_i5QChar;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK7QString3argIS_Lb1EEES_RKT_i5QChar
_ZNK7QString3argIS_Lb1EEES_RKT_i5QChar:
.LFB30257:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$80, %rsp
	.seh_stackalloc	80
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movl	%r9d, 40(%rbp)
	movq	32(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringViewC1ERK7QString
	movq	16(%rbp), %rcx
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movl	40(%rbp), %r9d
	leaq	-32(%rbp), %r8
	movq	24(%rbp), %rax
	movzwl	48(%rbp), %edx
	movw	%dx, 32(%rsp)
	movq	%rax, %rdx
	movq	__imp__ZNK7QString8arg_implE14QAnyStringViewi5QChar(%rip), %rax
	call	*%rax
	movq	16(%rbp), %rax
	addq	$80, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringEC1IS0_vEERKT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringEC1IS0_vEERKT_
	.def	_ZN5QListI7QStringEC1IS0_vEERKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringEC1IS0_vEERKT_
_ZN5QListI7QStringEC1IS0_vEERKT_:
.LFB30260:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEC1Ev
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
.LEHB255:
	call	_ZN5QListI7QStringE6appendERKS0_
.LEHE255:
	jmp	.L1044
.L1043:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB256:
	call	_Unwind_Resume
	nop
.LEHE256:
.L1044:
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA30260:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE30260-.LLSDACSB30260
.LLSDACSB30260:
	.uleb128 .LEHB255-.LFB30260
	.uleb128 .LEHE255-.LEHB255
	.uleb128 .L1043-.LFB30260
	.uleb128 0
	.uleb128 .LEHB256-.LFB30260
	.uleb128 .LEHE256-.LEHB256
	.uleb128 0
	.uleb128 0
.LLSDACSE30260:
	.section	.text$_ZN5QListI7QStringEC1IS0_vEERKT_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEEC2Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEEC2Ev
	.def	_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEEC2Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEEC2Ev
_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEEC2Ev:
.LFB30265:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEE8_StorageIS3_Lb1EEC1Ev
	movq	16(%rbp), %rax
	movb	$0, 4(%rax)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt17_Optional_payloadI6QFlagsIN11QFileDevice10PermissionEELb1ELb1ELb1EEC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt17_Optional_payloadI6QFlagsIN11QFileDevice10PermissionEELb1ELb1ELb1EEC1Ev
	.def	_ZNSt17_Optional_payloadI6QFlagsIN11QFileDevice10PermissionEELb1ELb1ELb1EEC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt17_Optional_payloadI6QFlagsIN11QFileDevice10PermissionEELb1ELb1ELb1EEC1Ev
_ZNSt17_Optional_payloadI6QFlagsIN11QFileDevice10PermissionEELb1ELb1ELb1EEC1Ev:
.LFB30268:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEEC2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt14_Optional_baseI6QFlagsIN11QFileDevice10PermissionEELb1ELb1EEC2Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt14_Optional_baseI6QFlagsIN11QFileDevice10PermissionEELb1ELb1EEC2Ev
	.def	_ZNSt14_Optional_baseI6QFlagsIN11QFileDevice10PermissionEELb1ELb1EEC2Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14_Optional_baseI6QFlagsIN11QFileDevice10PermissionEELb1ELb1EEC2Ev
_ZNSt14_Optional_baseI6QFlagsIN11QFileDevice10PermissionEELb1ELb1EEC2Ev:
.LFB30269:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt17_Optional_payloadI6QFlagsIN11QFileDevice10PermissionEELb1ELb1ELb1EEC1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt8optionalI6QFlagsIN11QFileDevice10PermissionEEEC1ESt9nullopt_t,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt8optionalI6QFlagsIN11QFileDevice10PermissionEEEC1ESt9nullopt_t
	.def	_ZNSt8optionalI6QFlagsIN11QFileDevice10PermissionEEEC1ESt9nullopt_t;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt8optionalI6QFlagsIN11QFileDevice10PermissionEEEC1ESt9nullopt_t
_ZNSt8optionalI6QFlagsIN11QFileDevice10PermissionEEEC1ESt9nullopt_t:
.LFB30272:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Optional_baseI6QFlagsIN11QFileDevice10PermissionEELb1ELb1EEC2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEoRES1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEoRES1_
	.def	_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEoRES1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEoRES1_
_ZN6QFlagsIN13QIODeviceBase12OpenModeFlagEEoRES1_:
.LFB30274:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movl	(%rax), %eax
	orl	24(%rbp), %eax
	movl	%eax, %edx
	movq	16(%rbp), %rax
	movl	%edx, (%rax)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringElsEOS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringElsEOS0_
	.def	_ZN5QListI7QStringElsEOS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringElsEOS0_
_ZN5QListI7QStringElsEOS0_:
.LFB30280:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE6appendEOS0_
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZ4mainEUlvE_PKcESt26is_member_function_pointerIS1_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_OT0_
_ZN7QObject7connectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_OT0_:
.LFB30281:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$88, %rsp
	.seh_stackalloc	88
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZ4mainEUlvE_EOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %r8
	movq	32(%rbp), %rcx
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %r9
	leaq	-32(%rbp), %rdx
	movq	40(%rbp), %rax
	movl	$1, 40(%rsp)
	movq	%r8, 32(%rsp)
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN7QObject7connectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE
	movq	32(%rbp), %rax
	addq	$88, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
.LC63:
	.ascii "QList\0"
	.section	.text$_ZlsI7QStringENSt9enable_ifIX13conjunction_vISt11disjunctionIJSt10is_base_ofI5QListIT_ES5_EN11QTypeTraits20has_ostream_operatorI6QDebugS5_vEEEEEESA_E4typeESA_RKS6_,"x"
	.linkonce discard
	.globl	_ZlsI7QStringENSt9enable_ifIX13conjunction_vISt11disjunctionIJSt10is_base_ofI5QListIT_ES5_EN11QTypeTraits20has_ostream_operatorI6QDebugS5_vEEEEEESA_E4typeESA_RKS6_
	.def	_ZlsI7QStringENSt9enable_ifIX13conjunction_vISt11disjunctionIJSt10is_base_ofI5QListIT_ES5_EN11QTypeTraits20has_ostream_operatorI6QDebugS5_vEEEEEESA_E4typeESA_RKS6_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZlsI7QStringENSt9enable_ifIX13conjunction_vISt11disjunctionIJSt10is_base_ofI5QListIT_ES5_EN11QTypeTraits20has_ostream_operatorI6QDebugS5_vEEEEEESA_E4typeESA_RKS6_
_ZlsI7QStringENSt9enable_ifIX13conjunction_vISt11disjunctionIJSt10is_base_ofI5QListIT_ES5_EN11QTypeTraits20has_ostream_operatorI6QDebugS5_vEEEEEESA_E4typeESA_RKS6_:
.LFB30285:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR6QDebugEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QDebugC1EOS_
	movq	32(%rbp), %rax
	movq	48(%rbp), %rcx
	leaq	-8(%rbp), %rdx
	movq	%rcx, %r9
	leaq	.LC63(%rip), %r8
	movq	%rax, %rcx
.LEHB257:
	call	_ZN9QtPrivate24printSequentialContainerI5QListI7QStringEEE6QDebugS4_PKcRKT_
.LEHE257:
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	jmp	.L1059
.L1058:
	movq	%rax, %rbx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB258:
	call	_Unwind_Resume
.LEHE258:
.L1059:
	movq	32(%rbp), %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA30285:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE30285-.LLSDACSB30285
.LLSDACSB30285:
	.uleb128 .LEHB257-.LFB30285
	.uleb128 .LEHE257-.LEHB257
	.uleb128 .L1058-.LFB30285
	.uleb128 0
	.uleb128 .LEHB258-.LFB30285
	.uleb128 .LEHE258-.LEHB258
	.uleb128 0
	.uleb128 0
.LLSDACSE30285:
	.section	.text$_ZlsI7QStringENSt9enable_ifIX13conjunction_vISt11disjunctionIJSt10is_base_ofI5QListIT_ES5_EN11QTypeTraits20has_ostream_operatorI6QDebugS5_vEEEEEESA_E4typeESA_RKS6_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZN7QObject7connectIM12QLocalSocketFvvEMS_FvvEEEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE,"x"
	.linkonce discard
	.globl	_ZN7QObject7connectIM12QLocalSocketFvvEMS_FvvEEEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE
	.def	_ZN7QObject7connectIM12QLocalSocketFvvEMS_FvvEEEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM12QLocalSocketFvvEMS_FvvEEEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE
_ZN7QObject7connectIM12QLocalSocketFvvEMS_FvvEEEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE:
.LFB30286:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$120, %rsp
	.seh_stackalloc	120
	leaq	112(%rsp), %rbp
	.seh_setframe	%rbp, 112
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	%r9, 56(%rbp)
	movq	$0, -8(%rbp)
	cmpl	$2, 72(%rbp)
	je	.L1061
	cmpl	$3, 72(%rbp)
	jne	.L1062
.L1061:
	call	_ZN9QtPrivate15ConnectionTypesINS_4ListIJEEELb1EE5typesEv
	movq	%rax, -8(%rbp)
.L1062:
	movq	$0, -16(%rbp)
	movq	64(%rbp), %rax
	movq	%rax, -16(%rbp)
	movq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIM7QObjectFvvEEOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIM12QLocalSocketFvvEM7QObjectFvvEEENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_
	movq	%rax, %rcx
	movq	32(%rbp), %rax
	movq	56(%rbp), %r9
	leaq	-32(%rbp), %r10
	movq	40(%rbp), %rdx
	movq	__imp__ZN12QLocalSocket16staticMetaObjectE(%rip), %r8
	movq	%r8, 64(%rsp)
	movq	-8(%rbp), %r8
	movq	%r8, 56(%rsp)
	movl	72(%rbp), %r8d
	movl	%r8d, 48(%rsp)
	movq	%rcx, 40(%rsp)
	movq	-16(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%r10, %r8
	movq	%rax, %rcx
	movq	__imp__ZN7QObject11connectImplEPKS_PPvS1_S3_PN9QtPrivate15QSlotObjectBaseEN2Qt14ConnectionTypeEPKiPK11QMetaObject(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	addq	$120, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZZ4mainENKUlvE0_clEvEUlvE_PKcESt26is_member_function_pointerIS2_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_OT0_
_ZN7QObject7connectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_OT0_:
.LFB30288:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$88, %rsp
	.seh_stackalloc	88
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZ4mainENKUlvE0_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE
	movq	%rax, %r8
	movq	32(%rbp), %rcx
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %r9
	leaq	-32(%rbp), %rdx
	movq	40(%rbp), %rax
	movl	$1, 40(%rsp)
	movq	%r8, 32(%rsp)
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN7QObject7connectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE
	movq	32(%rbp), %rax
	addq	$88, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZ4mainEUlvE0_PKcESt26is_member_function_pointerIS1_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM12QLocalServerFvvEZ4mainEUlvE0_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM12QLocalServerFvvEZ4mainEUlvE0_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_OT0_
_ZN7QObject7connectIM12QLocalServerFvvEZ4mainEUlvE0_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_OT0_:
.LFB30289:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$88, %rsp
	.seh_stackalloc	88
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZ4mainEUlvE0_EOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %r8
	movq	32(%rbp), %rcx
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %r9
	leaq	-32(%rbp), %rdx
	movq	40(%rbp), %rax
	movl	$1, 40(%rsp)
	movq	%r8, 32(%rsp)
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN7QObject7connectIM12QLocalServerFvvEZ4mainEUlvE0_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_PKNS7_21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_N2Qt14ConnectionTypeE
	movq	32(%rbp), %rax
	addq	$88, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_
_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_:
.LFB30291:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer14defaultTypeForEi
	movl	%eax, %edx
	movq	40(%rbp), %rcx
	movl	32(%rbp), %eax
	movq	%rbx, %r9
	movq	%rcx, %r8
	movl	%eax, %ecx
	call	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_
_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EEvT_PKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_:
.LFB30292:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer14defaultTypeForEi
	movl	%eax, %edx
	movq	40(%rbp), %rcx
	movl	32(%rbp), %eax
	movq	%rbx, %r9
	movq	%rcx, %r8
	movl	%eax, %ecx
	call	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRSt8functionIFvvEEEONSt16remove_referenceIT_E4typeEOS5_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRSt8functionIFvvEEEONSt16remove_referenceIT_E4typeEOS5_
	.def	_ZSt4moveIRSt8functionIFvvEEEONSt16remove_referenceIT_E4typeEOS5_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRSt8functionIFvvEEEONSt16remove_referenceIT_E4typeEOS5_
_ZSt4moveIRSt8functionIFvvEEEONSt16remove_referenceIT_E4typeEOS5_:
.LFB30293:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt8functionIFvvEEC1EOS1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt8functionIFvvEEC1EOS1_
	.def	_ZNSt8functionIFvvEEC1EOS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt8functionIFvvEEC1EOS1_
_ZNSt8functionIFvvEEC1EOS1_:
.LFB30296:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	pxor	%xmm0, %xmm0
	movups	%xmm0, (%rax)
	movq	%xmm0, 16(%rax)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_baseC2Ev
	movq	24(%rbp), %rax
	movq	24(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 24(%rax)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt8functionIFvvEEcvbEv
	testb	%al, %al
	je	.L1074
	movq	24(%rbp), %rax
	movq	16(%rbp), %rcx
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, (%rcx)
	movq	%rdx, 8(%rcx)
	movq	24(%rbp), %rax
	movq	16(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 16(%rax)
	movq	24(%rbp), %rax
	movq	$0, 16(%rax)
	movq	24(%rbp), %rax
	movq	$0, 24(%rax)
.L1074:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZNSt8functionIFvvEEC2IZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_vEEOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt8functionIFvvEEC2IZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_vEEOT_
_ZNSt8functionIFvvEEC2IZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_vEEOT_:
.LFB30298:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	pxor	%xmm0, %xmm0
	movups	%xmm0, (%rax)
	movq	%xmm0, 16(%rax)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_baseC2Ev
	movq	16(%rbp), %rax
	movq	$0, 24(%rax)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E21_M_not_empty_functionIS6_EEbRKT_
	testb	%al, %al
	je	.L1077
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E15_M_init_functorIS6_EEvRSt9_Any_dataOT_
	movq	16(%rbp), %rax
	leaq	_ZNSt17_Function_handlerIFvvEZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_invokeERKSt9_Any_data(%rip), %rdx
	movq	%rdx, 24(%rax)
	movq	16(%rbp), %rax
	leaq	_ZNSt17_Function_handlerIFvvEZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS8_St18_Manager_operation(%rip), %rdx
	movq	%rdx, 16(%rax)
.L1077:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt8functionIFvvEEC1IZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_vEEOT_;	.scl	3;	.type	32;	.endef
	.set	_ZNSt8functionIFvvEEC1IZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_vEEOT_,_ZNSt8functionIFvvEEC2IZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_vEEOT_
	.align 2
	.def	_ZNSt8functionIFvvEEC2IZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_vEEOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt8functionIFvvEEC2IZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_vEEOT_
_ZNSt8functionIFvvEEC2IZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_vEEOT_:
.LFB30301:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	pxor	%xmm0, %xmm0
	movups	%xmm0, (%rax)
	movq	%xmm0, 16(%rax)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_baseC2Ev
	movq	16(%rbp), %rax
	movq	$0, 24(%rax)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E21_M_not_empty_functionIS5_EEbRKT_
	testb	%al, %al
	je	.L1080
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E15_M_init_functorIS5_EEvRSt9_Any_dataOT_
	movq	16(%rbp), %rax
	leaq	_ZNSt17_Function_handlerIFvvEZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_invokeERKSt9_Any_data(%rip), %rdx
	movq	%rdx, 24(%rax)
	movq	16(%rbp), %rax
	leaq	_ZNSt17_Function_handlerIFvvEZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_managerERSt9_Any_dataRKS7_St18_Manager_operation(%rip), %rdx
	movq	%rdx, 16(%rax)
.L1080:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt8functionIFvvEEC1IZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_vEEOT_;	.scl	3;	.type	32;	.endef
	.set	_ZNSt8functionIFvvEEC1IZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_vEEOT_,_ZNSt8functionIFvvEEC2IZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_vEEOT_
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E:
	.space 1
_ZSt13disjunction_vIJSt14is_convertibleIM10MainWindowFvbEPKcESt7is_sameIS3_11QMetaMethodES0_IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_S5_ES7_ISD_S8_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM10MainWindowFvbEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESC_PKNSA_21ContextTypeForFunctorIT0_vE11ContextTypeEOSI_N2Qt14ConnectionTypeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM10MainWindowFvbEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESC_PKNSA_21ContextTypeForFunctorIT0_vE11ContextTypeEOSI_N2Qt14ConnectionTypeE
_ZN7QObject7connectIM10MainWindowFvbEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESC_PKNSA_21ContextTypeForFunctorIT0_vE11ContextTypeEOSI_N2Qt14ConnectionTypeE:
.LFB30303:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -48(%rbp)
	movq	%rdx, -40(%rbp)
	movq	%r9, 56(%rbp)
	movl	$1, -12(%rbp)
	movl	$1, -16(%rbp)
	movq	$0, -8(%rbp)
	cmpl	$2, 72(%rbp)
	je	.L1082
	cmpl	$3, 72(%rbp)
	jne	.L1083
.L1082:
	call	_ZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEv
	movq	%rax, -8(%rbp)
.L1083:
	movq	$0, -24(%rbp)
	movq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIM10MainWindowFvbEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSA_
	movq	%rax, %rcx
	movq	32(%rbp), %rax
	movq	56(%rbp), %r9
	leaq	-48(%rbp), %r10
	movq	40(%rbp), %rdx
	movq	.refptr._ZN10MainWindow16staticMetaObjectE(%rip), %r8
	movq	%r8, 64(%rsp)
	movq	-8(%rbp), %r8
	movq	%r8, 56(%rsp)
	movl	72(%rbp), %r8d
	movl	%r8d, 48(%rsp)
	movq	%rcx, 40(%rsp)
	movq	-24(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%r10, %r8
	movq	%rax, %rcx
	movq	__imp__ZN7QObject11connectImplEPKS_PPvS1_S3_PN9QtPrivate15QSlotObjectBaseEN2Qt14ConnectionTypeEPKiPK11QMetaObject(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_PKcESt26is_member_function_pointerIS3_EEE:
	.space 1
	.text
	.def	_ZN6QTimer10singleShotIiZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EEvT_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EEvT_OT0_
_ZN6QTimer10singleShotIiZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EEvT_OT0_:
.LFB30306:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer14defaultTypeForEi
	movl	%eax, %edx
	movl	32(%rbp), %eax
	movq	%rbx, %r9
	movl	$0, %r8d
	movl	%eax, %ecx
	call	_ZN6QTimer10singleShotIiZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS9_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNSt8functionIFvvEEC2IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_vEEOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt8functionIFvvEEC2IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_vEEOT_
_ZNSt8functionIFvvEEC2IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_vEEOT_:
.LFB30308:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	pxor	%xmm0, %xmm0
	movups	%xmm0, (%rax)
	movq	%xmm0, 16(%rax)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_baseC2Ev
	movq	16(%rbp), %rax
	movq	$0, 24(%rax)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E21_M_not_empty_functionIS4_EEbRKT_
	testb	%al, %al
	je	.L1088
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E15_M_init_functorIS4_EEvRSt9_Any_dataOT_
	movq	16(%rbp), %rax
	leaq	_ZNSt17_Function_handlerIFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_invokeERKSt9_Any_data(%rip), %rdx
	movq	%rdx, 24(%rax)
	movq	16(%rbp), %rax
	leaq	_ZNSt17_Function_handlerIFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS6_St18_Manager_operation(%rip), %rdx
	movq	%rdx, 16(%rax)
.L1088:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt8functionIFvvEEC1IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_vEEOT_;	.scl	3;	.type	32;	.endef
	.set	_ZNSt8functionIFvvEEC1IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_vEEOT_,_ZNSt8functionIFvvEEC2IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_vEEOT_
	.align 2
	.def	_ZNSt8functionIFvvEEC2IZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_vEEOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt8functionIFvvEEC2IZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_vEEOT_
_ZNSt8functionIFvvEEC2IZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_vEEOT_:
.LFB30311:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	pxor	%xmm0, %xmm0
	movups	%xmm0, (%rax)
	movq	%xmm0, 16(%rax)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_baseC2Ev
	movq	16(%rbp), %rax
	movq	$0, 24(%rax)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E21_M_not_empty_functionIS3_EEbRKT_
	testb	%al, %al
	je	.L1091
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E15_M_init_functorIS3_EEvRSt9_Any_dataOT_
	movq	16(%rbp), %rax
	leaq	_ZNSt17_Function_handlerIFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_invokeERKSt9_Any_data(%rip), %rdx
	movq	%rdx, 24(%rax)
	movq	16(%rbp), %rax
	leaq	_ZNSt17_Function_handlerIFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_managerERSt9_Any_dataRKS5_St18_Manager_operation(%rip), %rdx
	movq	%rdx, 16(%rax)
.L1091:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt8functionIFvvEEC1IZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_vEEOT_;	.scl	3;	.type	32;	.endef
	.set	_ZNSt8functionIFvvEEC1IZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_vEEOT_,_ZNSt8functionIFvvEEC2IZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_vEEOT_
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZZ4mainENKUlvE1_clEvEUlvE_PKcESt26is_member_function_pointerIS2_EEE:
	.space 1
	.text
	.def	_ZN6QTimer10singleShotIiZZ4mainENKUlvE1_clEvEUlvE_EEvT_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZZ4mainENKUlvE1_clEvEUlvE_EEvT_OT0_
_ZN6QTimer10singleShotIiZZ4mainENKUlvE1_clEvEUlvE_EEvT_OT0_:
.LFB30313:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZ4mainENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer14defaultTypeForEi
	movl	%eax, %edx
	movl	32(%rbp), %eax
	movq	%rbx, %r9
	movl	$0, %r8d
	movl	%eax, %ecx
	call	_ZN6QTimer10singleShotIiZZ4mainENKUlvE1_clEvEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIZ4mainEUlvE1_PKcESt26is_member_function_pointerIS1_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM16AsyncInitializerFvvEZ4mainEUlvE1_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM16AsyncInitializerFvvEZ4mainEUlvE1_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_OT0_
_ZN7QObject7connectIM16AsyncInitializerFvvEZ4mainEUlvE1_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_OT0_:
.LFB30314:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$88, %rsp
	.seh_stackalloc	88
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZ4mainEUlvE1_EOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %r8
	movq	32(%rbp), %rcx
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %r9
	leaq	-32(%rbp), %rdx
	movq	40(%rbp), %rax
	movl	$1, 40(%rsp)
	movq	%r8, 32(%rsp)
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN7QObject7connectIM16AsyncInitializerFvvEZ4mainEUlvE1_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_PKNS7_21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_N2Qt14ConnectionTypeE
	movq	32(%rbp), %rax
	addq	$88, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE
	.def	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE
_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE:
.LFB30365:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE
	.def	_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE
_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE:
.LFB30367:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EED2Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EED2Ev
	.def	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EED2Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EED2Ev
_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB30443:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	leaq	16+_ZTVSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE(%rip), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE19_M_release_last_useEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE19_M_release_last_useEv
	.def	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE19_M_release_last_useEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE19_M_release_last_useEv
_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE19_M_release_last_useEv:
.LFB30446:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$80, %rsp
	.seh_stackalloc	80
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	addq	$16, %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	*%rdx
	movq	16(%rbp), %rax
	addq	$12, %rax
	movq	%rax, -8(%rbp)
	movl	$-1, -12(%rbp)
	call	_ZL18__gthread_active_pv
	testl	%eax, %eax
	sete	%al
	testb	%al, %al
	je	.L1102
	movq	-8(%rbp), %rax
	movq	%rax, -24(%rbp)
	movl	-12(%rbp), %eax
	movl	%eax, -28(%rbp)
	movq	-24(%rbp), %rax
	movl	(%rax), %eax
	movl	%eax, -32(%rbp)
	movq	-24(%rbp), %rax
	movl	(%rax), %edx
	movl	-28(%rbp), %eax
	addl	%eax, %edx
	movq	-24(%rbp), %rax
	movl	%edx, (%rax)
	movl	-32(%rbp), %eax
	jmp	.L1104
.L1102:
	movq	-8(%rbp), %rax
	movq	%rax, -40(%rbp)
	movl	-12(%rbp), %eax
	movl	%eax, -44(%rbp)
	movl	-44(%rbp), %edx
	movq	-40(%rbp), %rax
	lock xaddl	%edx, (%rax)
	movl	%edx, %eax
	nop
.L1104:
	cmpl	$1, %eax
	sete	%al
	testb	%al, %al
	je	.L1107
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	addq	$24, %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	*%rdx
.L1107:
	nop
	addq	$80, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E,"x"
	.linkonce discard
	.globl	_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E
	.def	_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E
_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E:
.LFB30448:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -8(%rbp)
	movl	$1, -12(%rbp)
	movl	$4, -16(%rbp)
	movl	-12(%rbp), %edx
	movq	-8(%rbp), %rax
	negl	%edx
	lock xaddl	%edx, (%rax)
	movl	%edx, %eax
	cmpl	$1, %eax
	setne	%al
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	.def	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE:
.LFB30464:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QAtomicOpsIiE11loadRelaxedIiEET_RKSt6atomicIS2_E,"x"
	.linkonce discard
	.globl	_ZN10QAtomicOpsIiE11loadRelaxedIiEET_RKSt6atomicIS2_E
	.def	_ZN10QAtomicOpsIiE11loadRelaxedIiEET_RKSt6atomicIS2_E;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QAtomicOpsIiE11loadRelaxedIiEET_RKSt6atomicIS2_E
_ZN10QAtomicOpsIiE11loadRelaxedIiEET_RKSt6atomicIS2_E:
.LFB30466:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -8(%rbp)
	movl	$0, -12(%rbp)
	movl	-12(%rbp), %eax
	movl	$65535, %edx
	movl	%eax, %ecx
	call	_ZStanSt12memory_orderSt23__memory_order_modifier
	movl	%eax, -16(%rbp)
	call	_ZSt23__is_constant_evaluatedv
	testb	%al, %al
	je	.L1114
	cmpl	$3, -16(%rbp)
	jne	.L1114
	movl	$1, %eax
	jmp	.L1115
.L1114:
	movl	$0, %eax
.L1115:
	testb	%al, %al
	call	_ZSt23__is_constant_evaluatedv
	testb	%al, %al
	je	.L1117
	cmpl	$4, -16(%rbp)
	jne	.L1117
	movl	$1, %eax
	jmp	.L1118
.L1117:
	movl	$0, %eax
.L1118:
	testb	%al, %al
	movq	-8(%rbp), %rax
	movl	(%rax), %eax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN10QAtomicOpsIiE18fetchAndAddRelaxedIiEET_RSt6atomicIS2_EN19QAtomicAdditiveTypeIS2_E9AdditiveTE,"x"
	.linkonce discard
	.globl	_ZN10QAtomicOpsIiE18fetchAndAddRelaxedIiEET_RSt6atomicIS2_EN19QAtomicAdditiveTypeIS2_E9AdditiveTE
	.def	_ZN10QAtomicOpsIiE18fetchAndAddRelaxedIiEET_RSt6atomicIS2_EN19QAtomicAdditiveTypeIS2_E9AdditiveTE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QAtomicOpsIiE18fetchAndAddRelaxedIiEET_RSt6atomicIS2_EN19QAtomicAdditiveTypeIS2_E9AdditiveTE
_ZN10QAtomicOpsIiE18fetchAndAddRelaxedIiEET_RSt6atomicIS2_EN19QAtomicAdditiveTypeIS2_E9AdditiveTE:
.LFB30468:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -8(%rbp)
	movl	24(%rbp), %eax
	movl	%eax, -12(%rbp)
	movl	$0, -16(%rbp)
	movl	-12(%rbp), %edx
	movq	-8(%rbp), %rax
	lock xaddl	%edx, (%rax)
	movl	%edx, %eax
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate13QFlagsStorageIN10QArrayData11ArrayOptionEEC2ESt10in_place_tj,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate13QFlagsStorageIN10QArrayData11ArrayOptionEEC2ESt10in_place_tj
	.def	_ZN9QtPrivate13QFlagsStorageIN10QArrayData11ArrayOptionEEC2ESt10in_place_tj;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate13QFlagsStorageIN10QArrayData11ArrayOptionEEC2ESt10in_place_tj
_ZN9QtPrivate13QFlagsStorageIN10QArrayData11ArrayOptionEEC2ESt10in_place_tj:
.LFB30470:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt8exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_,"x"
	.linkonce discard
	.globl	_ZSt8exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_
	.def	_ZSt8exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_
_ZSt8exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_:
.LFB30583:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt10__exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt8exchangeIPcDnET_RS1_OT0_,"x"
	.linkonce discard
	.globl	_ZSt8exchangeIPcDnET_RS1_OT0_
	.def	_ZSt8exchangeIPcDnET_RS1_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8exchangeIPcDnET_RS1_OT0_
_ZSt8exchangeIPcDnET_RS1_OT0_:
.LFB30584:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt10__exchangeIPcDnET_RS1_OT0_
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt8exchangeIxiET_RS0_OT0_,"x"
	.linkonce discard
	.globl	_ZSt8exchangeIxiET_RS0_OT0_
	.def	_ZSt8exchangeIxiET_RS0_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8exchangeIxiET_RS0_OT0_
_ZSt8exchangeIxiET_RS0_OT0_:
.LFB30585:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt10__exchangeIxiET_RS0_OT0_
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIcE5derefEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIcE5derefEv
	.def	_ZN17QArrayDataPointerIcE5derefEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIcE5derefEv
_ZN17QArrayDataPointerIcE5derefEv:
.LFB30586:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1133
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN10QArrayData5derefEv
	testb	%al, %al
	je	.L1134
.L1133:
	movl	$1, %eax
	jmp	.L1135
.L1134:
	movl	$0, %eax
.L1135:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIcEptEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIcEptEv
	.def	_ZN17QArrayDataPointerIcEptEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIcEptEv
_ZN17QArrayDataPointerIcEptEv:
.LFB30587:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate12QPodArrayOpsIcE10destroyAllEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate12QPodArrayOpsIcE10destroyAllEv
	.def	_ZN9QtPrivate12QPodArrayOpsIcE10destroyAllEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate12QPodArrayOpsIcE10destroyAllEv
_ZN9QtPrivate12QPodArrayOpsIcE10destroyAllEv:
.LFB30588:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN15QTypedArrayDataIcE10deallocateEP10QArrayData,"x"
	.linkonce discard
	.globl	_ZN15QTypedArrayDataIcE10deallocateEP10QArrayData
	.def	_ZN15QTypedArrayDataIcE10deallocateEP10QArrayData;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN15QTypedArrayDataIcE10deallocateEP10QArrayData
_ZN15QTypedArrayDataIcE10deallocateEP10QArrayData:
.LFB30589:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movl	$16, %r8d
	movl	$1, %edx
	movq	%rax, %rcx
	movq	__imp__ZN10QArrayData10deallocateEPS_xx(%rip), %rax
	call	*%rax
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIcE3refEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIcE3refEv
	.def	_ZN17QArrayDataPointerIcE3refEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIcE3refEv
_ZN17QArrayDataPointerIcE3refEv:
.LFB30590:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1143
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN10QArrayData3refEv
.L1143:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN11QStringView10castHelperI5QCharEEPKDsPKT_,"x"
	.linkonce discard
	.globl	_ZN11QStringView10castHelperI5QCharEEPKDsPKT_
	.def	_ZN11QStringView10castHelperI5QCharEEPKDsPKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN11QStringView10castHelperI5QCharEEPKDsPKT_
_ZN11QStringView10castHelperI5QCharEEPKDsPKT_:
.LFB30599:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QAnyStringView10encodeTypeI5QCharEEyPKT_x,"x"
	.linkonce discard
	.globl	_ZN14QAnyStringView10encodeTypeI5QCharEEyPKT_x
	.def	_ZN14QAnyStringView10encodeTypeI5QCharEEyPKT_x;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QAnyStringView10encodeTypeI5QCharEEyPKT_x
_ZN14QAnyStringView10encodeTypeI5QCharEEyPKT_x:
.LFB30603:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIK5QCharEEbPT_x
	movzbl	%al, %eax
	salq	$62, %rax
	movq	%rax, %rdx
	movq	24(%rbp), %rax
	orq	%rax, %rdx
	movabsq	$-9223372036854775808, %rax
	orq	%rdx, %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_,"x"
	.linkonce discard
	.globl	_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
	.def	_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_:
.LFB30608:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt8exchangeIPDsDnET_RS1_OT0_,"x"
	.linkonce discard
	.globl	_ZSt8exchangeIPDsDnET_RS1_OT0_
	.def	_ZSt8exchangeIPDsDnET_RS1_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8exchangeIPDsDnET_RS1_OT0_
_ZSt8exchangeIPDsDnET_RS1_OT0_:
.LFB30609:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt10__exchangeIPDsDnET_RS1_OT0_
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIDsE5derefEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsE5derefEv
	.def	_ZN17QArrayDataPointerIDsE5derefEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsE5derefEv
_ZN17QArrayDataPointerIDsE5derefEv:
.LFB30610:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1153
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN10QArrayData5derefEv
	testb	%al, %al
	je	.L1154
.L1153:
	movl	$1, %eax
	jmp	.L1155
.L1154:
	movl	$0, %eax
.L1155:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIDsEptEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsEptEv
	.def	_ZN17QArrayDataPointerIDsEptEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsEptEv
_ZN17QArrayDataPointerIDsEptEv:
.LFB30611:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate12QPodArrayOpsIDsE10destroyAllEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate12QPodArrayOpsIDsE10destroyAllEv
	.def	_ZN9QtPrivate12QPodArrayOpsIDsE10destroyAllEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate12QPodArrayOpsIDsE10destroyAllEv
_ZN9QtPrivate12QPodArrayOpsIDsE10destroyAllEv:
.LFB30612:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN15QTypedArrayDataIDsE10deallocateEP10QArrayData,"x"
	.linkonce discard
	.globl	_ZN15QTypedArrayDataIDsE10deallocateEP10QArrayData
	.def	_ZN15QTypedArrayDataIDsE10deallocateEP10QArrayData;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN15QTypedArrayDataIDsE10deallocateEP10QArrayData
_ZN15QTypedArrayDataIDsE10deallocateEP10QArrayData:
.LFB30613:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movl	$16, %r8d
	movl	$2, %edx
	movq	%rax, %rcx
	movq	__imp__ZN10QArrayData10deallocateEPS_xx(%rip), %rax
	call	*%rax
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QAnyStringView10encodeTypeIcEEyPKT_x,"x"
	.linkonce discard
	.globl	_ZN14QAnyStringView10encodeTypeIcEEyPKT_x
	.def	_ZN14QAnyStringView10encodeTypeIcEEyPKT_x;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QAnyStringView10encodeTypeIcEEyPKT_x
_ZN14QAnyStringView10encodeTypeIcEEyPKT_x:
.LFB30616:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIKcEEbPT_x
	movzbl	%al, %eax
	salq	$62, %rax
	movq	%rax, %rdx
	movq	24(%rbp), %rax
	orq	%rdx, %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerIDsE3refEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsE3refEv
	.def	_ZN17QArrayDataPointerIDsE3refEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsE3refEv
_ZN17QArrayDataPointerIDsE3refEv:
.LFB30617:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1165
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN10QArrayData3refEv
.L1165:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE5derefEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE5derefEv
	.def	_ZN17QArrayDataPointerI7QStringE5derefEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE5derefEv
_ZN17QArrayDataPointerI7QStringE5derefEv:
.LFB30656:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1167
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN10QArrayData5derefEv
	testb	%al, %al
	je	.L1168
.L1167:
	movl	$1, %eax
	jmp	.L1169
.L1168:
	movl	$0, %eax
.L1169:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringEptEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringEptEv
	.def	_ZN17QArrayDataPointerI7QStringEptEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringEptEv
_ZN17QArrayDataPointerI7QStringEptEv:
.LFB30657:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16QGenericArrayOpsI7QStringE10destroyAllEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10destroyAllEv
	.def	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10destroyAllEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10destroyAllEv
_ZN9QtPrivate16QGenericArrayOpsI7QStringE10destroyAllEv:
.LFB30658:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE3endEv
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	movq	%rbx, %rdx
	movq	%rax, %rcx
	call	_ZSt7destroyIP7QStringEvT_S2_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN15QTypedArrayDataI7QStringE10deallocateEP10QArrayData,"x"
	.linkonce discard
	.globl	_ZN15QTypedArrayDataI7QStringE10deallocateEP10QArrayData
	.def	_ZN15QTypedArrayDataI7QStringE10deallocateEP10QArrayData;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN15QTypedArrayDataI7QStringE10deallocateEP10QArrayData
_ZN15QTypedArrayDataI7QStringE10deallocateEP10QArrayData:
.LFB30659:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movl	$16, %r8d
	movl	$24, %edx
	movq	%rax, %rcx
	movq	__imp__ZN10QArrayData10deallocateEPS_xx(%rip), %rax
	call	*%rax
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE,"x"
	.linkonce discard
	.globl	_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE
	.def	_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE
_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE:
.LFB30679:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1EEEES4_RKNS1_IT_T0_EE
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt10__exchangeIPN6QDebug6StreamEDnET_RS3_OT0_,"x"
	.linkonce discard
	.globl	_ZSt10__exchangeIPN6QDebug6StreamEDnET_RS3_OT0_
	.def	_ZSt10__exchangeIPN6QDebug6StreamEDnET_RS3_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt10__exchangeIPN6QDebug6StreamEDnET_RS3_OT0_
_ZSt10__exchangeIPN6QDebug6StreamEDnET_RS3_OT0_:
.LFB30748:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRPN6QDebug6StreamEEONSt16remove_referenceIT_E4typeEOS5_
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_
	.def	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_
_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_:
.LFB30786:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1000EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE,"x"
	.linkonce discard
	.globl	_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1000EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE
	.def	_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1000EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1000EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE
_ZNSt6chrono13duration_castINS_8durationIxSt5ratioILx1ELx1000000000EEEExS2_ILx1ELx1000EEEENSt9enable_ifIXsrNS_13__is_durationIT_EE5valueES8_E4typeERKNS1_IT0_T1_EE:
.LFB30819:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1000EEEES4_RKNS1_IT_T0_EE
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE4dataEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE4dataEv
	.def	_ZN17QArrayDataPointerI7QStringE4dataEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE4dataEv
_ZN17QArrayDataPointerI7QStringE4dataEv:
.LFB30913:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16QGenericArrayOpsI7QStringE10copyAppendEPKS1_S4_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10copyAppendEPKS1_S4_
	.def	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10copyAppendEPKS1_S4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10copyAppendEPKS1_S4_
_ZN9QtPrivate16QGenericArrayOpsI7QStringE10copyAppendEPKS1_S4_:
.LFB30916:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	24(%rbp), %rax
	cmpq	32(%rbp), %rax
	je	.L1190
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	movq	%rax, -8(%rbp)
	jmp	.L1188
.L1189:
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	movq	%rax, %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	movq	%rax, %rdx
	movq	-8(%rbp), %rax
	addq	%rdx, %rax
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rcx
	movq	24(%rbp), %rax
	movq	%rax, %rdx
	call	_ZN7QStringC1ERKS_
	addq	$24, 24(%rbp)
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	leaq	1(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 16(%rax)
.L1188:
	movq	24(%rbp), %rax
	cmpq	32(%rbp), %rax
	jb	.L1189
	jmp	.L1185
.L1190:
	nop
.L1185:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv
	.def	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv
_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv:
.LFB30923:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	jne	.L1192
	movl	$0, %eax
	jmp	.L1193
.L1192:
	movq	32(%rbp), %rax
	movq	8(%rax), %rbx
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movl	$16, %edx
	movq	%rax, %rcx
	call	_ZN15QTypedArrayDataI7QStringE9dataStartEP10QArrayDatax
	subq	%rax, %rbx
	movq	%rbx, %rdx
	sarq	$3, %rdx
	movabsq	$-6148914691236517205, %rax
	imulq	%rdx, %rax
.L1193:
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE5flagsEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE5flagsEv
	.def	_ZNK17QArrayDataPointerI7QStringE5flagsEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE5flagsEv
_ZNK17QArrayDataPointerI7QStringE5flagsEv:
.LFB30924:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1195
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movl	4(%rax), %eax
	movl	%eax, -4(%rbp)
	jmp	.L1197
.L1195:
	leaq	-4(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN6QFlagsIN10QArrayData11ArrayOptionEEC1ES1_
.L1197:
	movl	-4(%rbp), %eax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE5beginEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE5beginEv
	.def	_ZN17QArrayDataPointerI7QStringE5beginEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE5beginEv
_ZN17QArrayDataPointerI7QStringE5beginEv:
.LFB30927:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE4dataEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE3endEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE3endEv
	.def	_ZN17QArrayDataPointerI7QStringE3endEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE3endEv
_ZN17QArrayDataPointerI7QStringE3endEv:
.LFB30928:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE4dataEv
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	movq	%rax, %rcx
	movq	%rcx, %rax
	addq	%rax, %rax
	addq	%rcx, %rax
	salq	$3, %rax
	addq	%rdx, %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE4swapERS1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE4swapERS1_
	.def	_ZN17QArrayDataPointerI7QStringE4swapERS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE4swapERS1_
_ZN17QArrayDataPointerI7QStringE4swapERS1_:
.LFB30930:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_Z11qt_ptr_swapI15QTypedArrayDataI7QStringEEvRPT_S5_
	movq	24(%rbp), %rax
	leaq	8(%rax), %rdx
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_Z11qt_ptr_swapI7QStringEvRPT_S3_
	movq	24(%rbp), %rax
	leaq	16(%rax), %rdx
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringEptEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringEptEv
	.def	_ZNK17QArrayDataPointerI7QStringEptEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringEptEv
_ZNK17QArrayDataPointerI7QStringEptEv:
.LFB30931:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE10constBeginEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE10constBeginEv
	.def	_ZNK17QArrayDataPointerI7QStringE10constBeginEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE10constBeginEv
_ZNK17QArrayDataPointerI7QStringE10constBeginEv:
.LFB30932:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE4dataEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringE14const_iteratorC1EPKS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringE14const_iteratorC1EPKS0_
	.def	_ZN5QListI7QStringE14const_iteratorC1EPKS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringE14const_iteratorC1EPKS0_
_ZN5QListI7QStringE14const_iteratorC1EPKS0_:
.LFB30935:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE8constEndEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE8constEndEv
	.def	_ZNK17QArrayDataPointerI7QStringE8constEndEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE8constEndEv
_ZNK17QArrayDataPointerI7QStringE8constEndEv:
.LFB30936:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE4dataEv
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	movq	%rax, %rcx
	movq	%rcx, %rax
	addq	%rax, %rax
	addq	%rcx, %rax
	salq	$3, %rax
	addq	%rdx, %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringE11emplaceBackIJRKS0_EEERS0_DpOT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringE11emplaceBackIJRKS0_EEERS0_DpOT_
	.def	_ZN5QListI7QStringE11emplaceBackIJRKS0_EEERS0_DpOT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringE11emplaceBackIJRKS0_EEERS0_DpOT_
_ZN5QListI7QStringE11emplaceBackIJRKS0_EEERS0_DpOT_:
.LFB30937:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$48, %rsp
	.seh_stackalloc	48
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEptEv
	movq	%rax, %rsi
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEptEv
	movq	16(%rax), %rax
	movq	%rbx, %r8
	movq	%rax, %rdx
	movq	%rsi, %rcx
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJRKS1_EEEvxDpOT_
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE3endEv
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rax
	movl	$1, %edx
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE8iteratormiIiEENSt9enable_ifIX13is_integral_vIT_EES2_E4typeES5_
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE8iteratordeEv
	addq	$48, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1Ev
	.def	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1Ev
_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1Ev:
.LFB31078:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EE7_M_swapERS2_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EE7_M_swapERS2_
	.def	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EE7_M_swapERS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EE7_M_swapERS2_
_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EE7_M_swapERS2_:
.LFB31079:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rdx
	movq	24(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rdx, (%rax)
	nop
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate13QFlagsStorageIN4QDir8SortFlagEEC2ESt10in_place_ti,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate13QFlagsStorageIN4QDir8SortFlagEEC2ESt10in_place_ti
	.def	_ZN9QtPrivate13QFlagsStorageIN4QDir8SortFlagEEC2ESt10in_place_ti;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate13QFlagsStorageIN4QDir8SortFlagEEC2ESt10in_place_ti
_ZN9QtPrivate13QFlagsStorageIN4QDir8SortFlagEEC2ESt10in_place_ti:
.LFB31106:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate13QFlagsStorageIN4QDir6FilterEEC2ESt10in_place_ti,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate13QFlagsStorageIN4QDir6FilterEEC2ESt10in_place_ti
	.def	_ZN9QtPrivate13QFlagsStorageIN4QDir6FilterEEC2ESt10in_place_ti;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate13QFlagsStorageIN4QDir6FilterEEC2ESt10in_place_ti
_ZN9QtPrivate13QFlagsStorageIN4QDir6FilterEEC2ESt10in_place_ti:
.LFB31109:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN9QtPrivateL30checkTypeIsSuitableForMetaTypeI8QVariantEEbv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL30checkTypeIsSuitableForMetaTypeI8QVariantEEbv
_ZN9QtPrivateL30checkTypeIsSuitableForMetaTypeI8QVariantEEbv:
.LFB31300:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN9QtPrivate25QMetaTypeInterfaceWrapperI8QVariantE8metaTypeE
	.section	.rdata$_ZN9QtPrivate25QMetaTypeInterfaceWrapperI8QVariantE8metaTypeE,"dr"
	.linkonce same_size
	.align 32
_ZN9QtPrivate25QMetaTypeInterfaceWrapperI8QVariantE8metaTypeE:
	.word	1
	.word	8
	.long	32
	.long	49159
	.long	41
	.quad	0
	.quad	_ZN12QMetaTypeId2I8QVariantE11nameAsArrayE
	.quad	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_
	.quad	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENUlPKNS_18QMetaTypeInterfaceEPvPKvE_4_FUNES5_S6_S8_
	.quad	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENUlPKNS_18QMetaTypeInterfaceEPvS6_E_4_FUNES5_S6_S6_
	.quad	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_
	.quad	_ZN9QtPrivate24QEqualityOperatorForTypeI8QVariantLb1EE6equalsEPKNS_18QMetaTypeInterfaceEPKvS7_
	.quad	0
	.quad	_ZN9QtPrivate27QDebugStreamOperatorForTypeI8QVariantLb1EE11debugStreamEPKNS_18QMetaTypeInterfaceER6QDebugPKv
	.quad	_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE13dataStreamOutEPKNS_18QMetaTypeInterfaceER11QDataStreamPKv
	.quad	_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE12dataStreamInEPKNS_18QMetaTypeInterfaceER11QDataStreamPv
	.quad	0
	.section	.text$_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_
	.def	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_
_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_:
.LFB31305:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rdx
	movl	$32, %ecx
	call	_ZnwyPv
	movq	%rax, %rcx
	call	_ZN8QVariantC1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_,"x"
	.linkonce discard
	.globl	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_
	.def	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_
_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_:
.LFB31306:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	movl	$0, %ecx
	call	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE13getDefaultCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvPKvE_clES5_S6_S8_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvPKvE_clES5_S6_S8_
	.def	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvPKvE_clES5_S6_S8_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvPKvE_clES5_S6_S8_
_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvPKvE_clES5_S6_S8_:
.LFB31309:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%r12
	.seh_pushreg	%r12
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$32, %rsp
	.seh_stackalloc	32
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 48(%rbp)
	movq	%rdx, 56(%rbp)
	movq	%r8, 64(%rbp)
	movq	%r9, 72(%rbp)
	movq	64(%rbp), %rbx
	movq	%rbx, %rdx
	movl	$32, %ecx
	call	_ZnwyPv
	movq	%rax, %rsi
	movl	$1, %r12d
	movq	72(%rbp), %rax
	movq	%rax, %rdx
	movq	%rsi, %rcx
	movq	__imp__ZN8QVariantC1ERKS_(%rip), %rax
.LEHB259:
	call	*%rax
.LEHE259:
	jmp	.L1225
.L1224:
	movq	%rax, %rdi
	testb	%r12b, %r12b
	je	.L1223
	movq	%rbx, %rdx
	movq	%rsi, %rcx
	call	_ZdlPvS_
.L1223:
	movq	%rdi, %rax
	movq	%rax, %rcx
.LEHB260:
	call	_Unwind_Resume
	nop
.LEHE260:
.L1225:
	addq	$32, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%r12
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31309:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31309-.LLSDACSB31309
.LLSDACSB31309:
	.uleb128 .LEHB259-.LFB31309
	.uleb128 .LEHE259-.LEHB259
	.uleb128 .L1224-.LFB31309
	.uleb128 0
	.uleb128 .LEHB260-.LFB31309
	.uleb128 .LEHE260-.LEHB260
	.uleb128 0
	.uleb128 0
.LLSDACSE31309:
	.section	.text$_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvPKvE_clES5_S6_S8_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENUlPKNS_18QMetaTypeInterfaceEPvPKvE_4_FUNES5_S6_S8_,"x"
	.linkonce discard
	.globl	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENUlPKNS_18QMetaTypeInterfaceEPvPKvE_4_FUNES5_S6_S8_
	.def	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENUlPKNS_18QMetaTypeInterfaceEPvPKvE_4_FUNES5_S6_S8_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENUlPKNS_18QMetaTypeInterfaceEPvPKvE_4_FUNES5_S6_S8_
_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENUlPKNS_18QMetaTypeInterfaceEPvPKvE_4_FUNES5_S6_S8_:
.LFB31310:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rcx
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rcx, %r9
	movq	%rdx, %r8
	movq	%rax, %rdx
	movl	$0, %ecx
	call	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getCopyCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvPKvE_clES5_S6_S8_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvS6_E_clES5_S6_S6_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvS6_E_clES5_S6_S6_
	.def	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvS6_E_clES5_S6_S6_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvS6_E_clES5_S6_S6_
_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvS6_E_clES5_S6_S6_:
.LFB31313:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	48(%rbp), %rax
	movq	%rax, %rdx
	movl	$32, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR8QVariantEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN8QVariantC1EOS_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENUlPKNS_18QMetaTypeInterfaceEPvS6_E_4_FUNES5_S6_S6_,"x"
	.linkonce discard
	.globl	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENUlPKNS_18QMetaTypeInterfaceEPvS6_E_4_FUNES5_S6_S6_
	.def	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENUlPKNS_18QMetaTypeInterfaceEPvS6_E_4_FUNES5_S6_S6_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENUlPKNS_18QMetaTypeInterfaceEPvS6_E_4_FUNES5_S6_S6_
_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENUlPKNS_18QMetaTypeInterfaceEPvS6_E_4_FUNES5_S6_S6_:
.LFB31314:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rcx
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rcx, %r9
	movq	%rdx, %r8
	movq	%rax, %rdx
	movl	$0, %ecx
	call	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE10getMoveCtrEvENKUlPKNS_18QMetaTypeInterfaceEPvS6_E_clES5_S6_S6_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_
	.def	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_
_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_:
.LFB31317:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_,"x"
	.linkonce discard
	.globl	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_
	.def	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_
_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENUlPKNS_18QMetaTypeInterfaceEPvE_4_FUNES5_S6_:
.LFB31318:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	movl	$0, %ecx
	call	_ZZN9QtPrivate16QMetaTypeForTypeI8QVariantE7getDtorEvENKUlPKNS_18QMetaTypeInterfaceEPvE_clES5_S6_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate25qMetaTypeInterfaceForTypeI8QVariantEEPKNS_18QMetaTypeInterfaceEv,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate25qMetaTypeInterfaceForTypeI8QVariantEEPKNS_18QMetaTypeInterfaceEv
	.def	_ZN9QtPrivate25qMetaTypeInterfaceForTypeI8QVariantEEPKNS_18QMetaTypeInterfaceEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate25qMetaTypeInterfaceForTypeI8QVariantEEPKNS_18QMetaTypeInterfaceEv
_ZN9QtPrivate25qMetaTypeInterfaceForTypeI8QVariantEEPKNS_18QMetaTypeInterfaceEv:
.LFB31301:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	leaq	_ZN9QtPrivate25QMetaTypeInterfaceWrapperI8QVariantE8metaTypeE(%rip), %rax
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_
_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_:
.LFB31364:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB261:
	call	*%rax
.LEHE261:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB262:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L1237
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L1238
.L1237:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L1238:
	movq	-8(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
.LEHE262:
	jmp	.L1242
.L1241:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB263:
	call	_Unwind_Resume
.LEHE263:
.L1242:
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31364:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31364-.LLSDACSB31364
.LLSDACSB31364:
	.uleb128 .LEHB261-.LFB31364
	.uleb128 .LEHE261-.LEHB261
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB262-.LFB31364
	.uleb128 .LEHE262-.LEHB262
	.uleb128 .L1241-.LFB31364
	.uleb128 0
	.uleb128 .LEHB263-.LFB31364
	.uleb128 .LEHE263-.LEHB263
	.uleb128 0
	.uleb128 0
.LLSDACSE31364:
	.text
	.seh_endproc
	.def	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_EUlPvE0_EES5_9QMetaTypeS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_EUlPvE0_EES5_9QMetaTypeS6_
_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_EUlPvE0_EES5_9QMetaTypeS6_:
.LFB31365:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB264:
	call	*%rax
.LEHE264:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB265:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L1244
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L1245
.L1244:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L1245:
	movq	-8(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate19AssociativeIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_
.LEHE265:
	jmp	.L1249
.L1248:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB266:
	call	_Unwind_Resume
.LEHE266:
.L1249:
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31365:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31365-.LLSDACSB31365
.LLSDACSB31365:
	.uleb128 .LEHB264-.LFB31365
	.uleb128 .LEHE264-.LEHB264
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB265-.LFB31365
	.uleb128 .LEHE265-.LEHB265
	.uleb128 .L1248-.LFB31365
	.uleb128 0
	.uleb128 .LEHB266-.LFB31365
	.uleb128 .LEHE266-.LEHB266
	.uleb128 0
	.uleb128 0
.LLSDACSE31365:
	.text
	.seh_endproc
	.def	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_
_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_:
.LFB31366:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB267:
	call	*%rax
.LEHE267:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB268:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L1251
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L1252
.L1251:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L1252:
	movq	-8(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
.LEHE268:
	jmp	.L1256
.L1255:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB269:
	call	_Unwind_Resume
.LEHE269:
.L1256:
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31366:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31366-.LLSDACSB31366
.LLSDACSB31366:
	.uleb128 .LEHB267-.LFB31366
	.uleb128 .LEHE267-.LEHB267
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB268-.LFB31366
	.uleb128 .LEHE268-.LEHB268
	.uleb128 .L1255-.LFB31366
	.uleb128 0
	.uleb128 .LEHB269-.LFB31366
	.uleb128 .LEHE269-.LEHB269
	.uleb128 0
	.uleb128 0
.LLSDACSE31366:
	.text
	.seh_endproc
	.def	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_EUlPvE0_EES5_9QMetaTypeS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_EUlPvE0_EES5_9QMetaTypeS6_
_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_EUlPvE0_EES5_9QMetaTypeS6_:
.LFB31367:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB270:
	call	*%rax
.LEHE270:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB271:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L1258
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L1259
.L1258:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L1259:
	movq	-8(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN9QtPrivate28associativeIteratorToVariantIN22QtMetaContainerPrivate24AssociativeConstIteratorEEE8QVariantRKT_ENKUlPvE0_clES7_
.LEHE271:
	jmp	.L1263
.L1262:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB272:
	call	_Unwind_Resume
.LEHE272:
.L1263:
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31367:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31367-.LLSDACSB31367
.LLSDACSB31367:
	.uleb128 .LEHB270-.LFB31367
	.uleb128 .LEHE270-.LEHB270
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB271-.LFB31367
	.uleb128 .LEHE271-.LEHB271
	.uleb128 .L1262-.LFB31367
	.uleb128 0
	.uleb128 .LEHB272-.LFB31367
	.uleb128 .LEHE272-.LEHB272
	.uleb128 0
	.uleb128 0
.LLSDACSE31367:
	.text
	.seh_endproc
	.def	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate18SequentialIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate18SequentialIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_
_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate18SequentialIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_:
.LFB31387:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB273:
	call	*%rax
.LEHE273:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB274:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L1265
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L1266
.L1265:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L1266:
	movq	-8(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate18SequentialIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
.LEHE274:
	jmp	.L1270
.L1269:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB275:
	call	_Unwind_Resume
.LEHE275:
.L1270:
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31387:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31387-.LLSDACSB31387
.LLSDACSB31387:
	.uleb128 .LEHB273-.LFB31387
	.uleb128 .LEHE273-.LEHB273
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB274-.LFB31387
	.uleb128 .LEHE274-.LEHB274
	.uleb128 .L1269-.LFB31387
	.uleb128 0
	.uleb128 .LEHB275-.LFB31387
	.uleb128 .LEHE275-.LEHB275
	.uleb128 0
	.uleb128 0
.LLSDACSE31387:
	.text
	.seh_endproc
	.def	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate23SequentialConstIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate23SequentialConstIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_
_ZN17QtIterablePrivateL15retrieveElementIZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate23SequentialConstIteratorEEE8QVariantRKT_EUlPvE_EES5_9QMetaTypeS6_:
.LFB31389:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantC1E9QMetaTypePKv(%rip), %rax
.LEHB276:
	call	*%rax
.LEHE276:
	call	_ZN9QMetaType8fromTypeI8QVariantEES_v
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rax, %rcx
.LEHB277:
	call	_ZeqRK9QMetaTypeS1_
	testb	%al, %al
	je	.L1272
	movq	32(%rbp), %rax
	movq	%rax, -8(%rbp)
	jmp	.L1273
.L1272:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariant4dataEv(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
.L1273:
	movq	-8(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN9QtPrivate27sequentialIteratorToVariantIN22QtMetaContainerPrivate23SequentialConstIteratorEEE8QVariantRKT_ENKUlPvE_clES7_
.LEHE277:
	jmp	.L1277
.L1276:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN8QVariantD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB278:
	call	_Unwind_Resume
.LEHE278:
.L1277:
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31389:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31389-.LLSDACSB31389
.LLSDACSB31389:
	.uleb128 .LEHB276-.LFB31389
	.uleb128 .LEHE276-.LEHB276
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB277-.LFB31389
	.uleb128 .LEHE277-.LEHB277
	.uleb128 .L1276-.LFB31389
	.uleb128 0
	.uleb128 .LEHB278-.LFB31389
	.uleb128 .LEHE278-.LEHB278
	.uleb128 0
	.uleb128 0
.LLSDACSE31389:
	.text
	.seh_endproc
	.section	.text$_ZNK14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE4dataEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE4dataEv
	.def	_ZNK14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE4dataEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE4dataEv
_ZNK14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE4dataEv:
.LFB31394:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rbx
	call	_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE11pointerMaskEv
	andq	%rbx, %rax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31394:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31394-.LLSDACSB31394
.LLSDACSB31394:
.LLSDACSE31394:
	.section	.text$_ZNK14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE4dataEv,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZN9QtPrivate13QFlagsStorageIN13AppMessageBox14StandardButtonEEC2ESt10in_place_tj,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate13QFlagsStorageIN13AppMessageBox14StandardButtonEEC2ESt10in_place_tj
	.def	_ZN9QtPrivate13QFlagsStorageIN13AppMessageBox14StandardButtonEEC2ESt10in_place_tj;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate13QFlagsStorageIN13AppMessageBox14StandardButtonEEC2ESt10in_place_tj
_ZN9QtPrivate13QFlagsStorageIN13AppMessageBox14StandardButtonEEC2ESt10in_place_tj:
.LFB31478:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%r8d, 24(%rbp)
	movq	16(%rbp), %rax
	movl	24(%rbp), %edx
	movl	%edx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE
	.def	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE
_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE:
.LFB31491:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE
	.def	_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE
_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE:
.LFB31497:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt10shared_ptrIbEC1ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt10shared_ptrIbEC1ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_
	.def	_ZNSt10shared_ptrIbEC1ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt10shared_ptrIbEC1ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_
_ZNSt10shared_ptrIbEC1ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_:
.LFB31501:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	32(%rbp), %rbx
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	movq	40(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EE6_M_getEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EE6_M_getEv
	.def	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EE6_M_getEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EE6_M_getEv
_ZNKSt19__shared_ptr_accessIbLN9__gnu_cxx12_Lock_policyE2ELb0ELb0EE6_M_getEv:
.LFB31502:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE3getEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE15_M_add_ref_copyEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE15_M_add_ref_copyEv
	.def	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE15_M_add_ref_copyEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE15_M_add_ref_copyEv
_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE15_M_add_ref_copyEv:
.LFB31503:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$80, %rsp
	.seh_stackalloc	80
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, -8(%rbp)
	movl	$1, -12(%rbp)
	call	_ZL18__gthread_active_pv
	testl	%eax, %eax
	sete	%al
	testb	%al, %al
	je	.L1290
	movq	-8(%rbp), %rax
	movq	%rax, -24(%rbp)
	movl	-12(%rbp), %eax
	movl	%eax, -28(%rbp)
	movq	-24(%rbp), %rax
	movl	(%rax), %edx
	movl	-28(%rbp), %eax
	addl	%eax, %edx
	movq	-24(%rbp), %rax
	movl	%edx, (%rax)
	jmp	.L1291
.L1290:
	movq	-8(%rbp), %rax
	movq	%rax, -40(%rbp)
	movl	-12(%rbp), %eax
	movl	%eax, -44(%rbp)
	movl	-44(%rbp), %edx
	movq	-40(%rbp), %rax
	lock addl	%edx, (%rax)
	nop
.L1291:
	nop
	nop
	addq	$80, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEvE1t
	.section	.rdata$_ZZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEvE1t,"dr"
	.linkonce same_size
	.align 8
_ZZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEvE1t:
	.long	1
	.long	0
	.section	.text$_ZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEv,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEv
	.def	_ZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEv
_ZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEv:
.LFB31504:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	leaq	_ZZN9QtPrivate15ConnectionTypesINS_4ListIJbEEELb1EE5typesEvE1t(%rip), %rax
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EOT_RNSt16remove_referenceIS9_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EOT_RNSt16remove_referenceIS9_E4typeE
_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EOT_RNSt16remove_referenceIS9_E4typeE:
.LFB31506:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_ESt8negationISt8is_finalIS9_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIM16AnnouncementFeedFvbEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSF_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIM16AnnouncementFeedFvbEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSF_
_ZN9QtPrivateL18makeCallableObjectIM16AnnouncementFeedFvbEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSF_:
.LFB31507:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 48(%rbp)
	movl	$1, -4(%rbp)
	movl	$96, %ecx
.LEHB279:
	call	_Znwy
.LEHE279:
	movq	%rax, %rbx
	movl	$1, %edi
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EOT_RNSt16remove_referenceIS9_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB280:
	call	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvEC1EOS9_
.LEHE280:
	movq	%rbx, %rax
	jmp	.L1301
.L1300:
	movq	%rax, %rsi
	testb	%dil, %dil
	je	.L1299
	movl	$96, %edx
	movq	%rbx, %rcx
	call	_ZdlPvy
.L1299:
	movq	%rsi, %rax
	movq	%rax, %rcx
.LEHB281:
	call	_Unwind_Resume
.LEHE281:
.L1301:
	addq	$56, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31507:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31507-.LLSDACSB31507
.LLSDACSB31507:
	.uleb128 .LEHB279-.LFB31507
	.uleb128 .LEHE279-.LEHB279
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB280-.LFB31507
	.uleb128 .LEHE280-.LEHB280
	.uleb128 .L1300-.LFB31507
	.uleb128 0
	.uleb128 .LEHB281-.LFB31507
	.uleb128 .LEHE281-.LEHB281
	.uleb128 0
	.uleb128 0
.LLSDACSE31507:
	.text
	.seh_endproc
	.def	_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EOT_RNSt16remove_referenceIS9_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EOT_RNSt16remove_referenceIS9_E4typeE
_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EOT_RNSt16remove_referenceIS9_E4typeE:
.LFB31508:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIPFvvEPKcESt7is_sameIS2_11QMetaMethodES0_IZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIS1_EEUlvE1_S4_ES6_ISG_S7_EEE:
	.space 1
	.text
	.def	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_
_ZN6QTimer10singleShotIiZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_:
.LFB31509:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movl	%edx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EOT_RNSt16remove_referenceIS9_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIPFvvEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIS1_EEUlvE1_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSD_
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer10toDurationEi
	movq	%rax, %rcx
	movq	48(%rbp), %rdx
	movl	40(%rbp), %eax
	movq	%rbx, %r9
	movq	%rdx, %r8
	movl	%eax, %edx
	movq	__imp__ZN6QTimer14singleShotImplENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEEN2Qt9TimerTypeEPK7QObjectPN9QtPrivate15QSlotObjectBaseE(%rip), %rax
	call	*%rax
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
_ZSt7forwardIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE:
.LFB31511:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIPFvvEPKcESt7is_sameIS2_11QMetaMethodES0_IZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_S4_ES6_ISC_S7_EEE:
	.space 1
	.text
	.def	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_
_ZN6QTimer10singleShotIiZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_:
.LFB31512:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movl	%edx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIPFvvEZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer10toDurationEi
	movq	%rax, %rcx
	movq	48(%rbp), %rdx
	movl	40(%rbp), %eax
	movq	%rbx, %r9
	movq	%rdx, %r8
	movl	%eax, %edx
	movq	__imp__ZN6QTimer14singleShotImplENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEEN2Qt9TimerTypeEPK7QObjectPN9QtPrivate15QSlotObjectBaseE(%rip), %rax
	call	*%rax
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEE8_StorageIS3_Lb1EEC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEE8_StorageIS3_Lb1EEC1Ev
	.def	_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEE8_StorageIS3_Lb1EEC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEE8_StorageIS3_Lb1EEC1Ev
_ZNSt22_Optional_payload_baseI6QFlagsIN11QFileDevice10PermissionEEE8_StorageIS3_Lb1EEC1Ev:
.LFB31516:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringE6appendEOS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringE6appendEOS0_
	.def	_ZN5QListI7QStringE6appendEOS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringE6appendEOS0_
_ZN5QListI7QStringE6appendEOS0_:
.LFB31517:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE11emplaceBackIJS0_EEERS0_DpOT_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZSt7forwardIZ4mainEUlvE_EOT_RNSt16remove_referenceIS1_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZ4mainEUlvE_EOT_RNSt16remove_referenceIS1_E4typeE
_ZSt7forwardIZ4mainEUlvE_EOT_RNSt16remove_referenceIS1_E4typeE:
.LFB31518:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZ4mainEUlvE_E:
	.space 1
_ZSt13disjunction_vIJSt14is_convertibleIM16QCoreApplicationFvNS1_14QPrivateSignalEEPKcESt7is_sameIS4_11QMetaMethodES0_IZ4mainEUlvE_S6_ES8_ISB_S9_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE
_ZN7QObject7connectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE:
.LFB31519:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -48(%rbp)
	movq	%rdx, -40(%rbp)
	movq	%r9, 56(%rbp)
	movl	$0, -12(%rbp)
	movl	$0, -16(%rbp)
	movq	$0, -8(%rbp)
	cmpl	$2, 72(%rbp)
	je	.L1313
	cmpl	$3, 72(%rbp)
	jne	.L1314
.L1313:
	call	_ZN9QtPrivate15ConnectionTypesINS_4ListIJN16QCoreApplication14QPrivateSignalEEEELb0EE5typesEv
	movq	%rax, -8(%rbp)
.L1314:
	movq	$0, -24(%rbp)
	movq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZ4mainEUlvE_EOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_
	movq	%rax, %rcx
	movq	32(%rbp), %rax
	movq	56(%rbp), %r9
	leaq	-48(%rbp), %r10
	movq	40(%rbp), %rdx
	movq	__imp__ZN16QCoreApplication16staticMetaObjectE(%rip), %r8
	movq	%r8, 64(%rsp)
	movq	-8(%rbp), %r8
	movq	%r8, 56(%rsp)
	movl	72(%rbp), %r8d
	movl	%r8d, 48(%rsp)
	movq	%rcx, 40(%rsp)
	movq	-24(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%r10, %r8
	movq	%rax, %rcx
	movq	__imp__ZN7QObject11connectImplEPKS_PPvS1_S3_PN9QtPrivate15QSlotObjectBaseEN2Qt14ConnectionTypeEPKiPK11QMetaObject(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate21lengthHelperContainerIcLy21EEENSt9enable_ifIXeqstT_Li1EExE4typeERAT0__KS2_,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate21lengthHelperContainerIcLy21EEENSt9enable_ifIXeqstT_Li1EExE4typeERAT0__KS2_
	.def	_ZN9QtPrivate21lengthHelperContainerIcLy21EEENSt9enable_ifIXeqstT_Li1EExE4typeERAT0__KS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate21lengthHelperContainerIcLy21EEENSt9enable_ifIXeqstT_Li1EExE4typeERAT0__KS2_
_ZN9QtPrivate21lengthHelperContainerIcLy21EEENSt9enable_ifIXeqstT_Li1EExE4typeERAT0__KS2_:
.LFB31523:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	call	_ZN3q2021is_constant_evaluatedEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L1317
	movq	16(%rbp), %rax
	movl	$21, %edx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15qstrnlen_helperEPKcy
	jmp	.L1318
.L1317:
	movq	16(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	$0, -16(%rbp)
	jmp	.L1319
.L1322:
	movq	-8(%rbp), %rdx
	movq	-16(%rbp), %rax
	addq	%rdx, %rax
	movzbl	(%rax), %eax
	testb	%al, %al
	jne	.L1320
	movq	-16(%rbp), %rax
	jmp	.L1321
.L1320:
	addq	$1, -16(%rbp)
.L1319:
	cmpq	$20, -16(%rbp)
	jbe	.L1322
	movl	$21, %eax
.L1321:
	nop
.L1318:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
.LC64:
	.ascii ", \0"
	.section	.text$_ZN9QtPrivate24printSequentialContainerI5QListI7QStringEEE6QDebugS4_PKcRKT_,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate24printSequentialContainerI5QListI7QStringEEE6QDebugS4_PKcRKT_
	.def	_ZN9QtPrivate24printSequentialContainerI5QListI7QStringEEE6QDebugS4_PKcRKT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate24printSequentialContainerI5QListI7QStringEEE6QDebugS4_PKcRKT_
_ZN9QtPrivate24printSequentialContainerI5QListI7QStringEEE6QDebugS4_PKcRKT_:
.LFB31524:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	40(%rbp), %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN16QDebugStateSaverC1ER6QDebug(%rip), %rax
.LEHB282:
	call	*%rax
.LEHE282:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QDebug7nospaceEv
	movq	%rax, %rcx
	movq	48(%rbp), %rax
	movq	%rax, %rdx
.LEHB283:
	call	_ZN6QDebuglsEPKc
	movl	$40, %edx
	movq	%rax, %rcx
	call	_ZN6QDebuglsEc
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE5beginEv
	movq	%rax, -16(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE3endEv
	movq	%rax, -24(%rbp)
	movq	-24(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratorneES2_
	testb	%al, %al
	je	.L1325
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratordeEv
	movq	%rax, %rdx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QDebuglsERK7QString
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE14const_iteratorppEv
	jmp	.L1325
.L1326:
	movq	40(%rbp), %rax
	leaq	.LC64(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN6QDebuglsEPKc
	movq	%rax, %rbx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratordeEv
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN6QDebuglsERK7QString
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE14const_iteratorppEv
.L1325:
	movq	-24(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE14const_iteratorneES2_
	testb	%al, %al
	jne	.L1326
	movq	40(%rbp), %rax
	movl	$41, %edx
	movq	%rax, %rcx
	call	_ZN6QDebuglsEc
.LEHE283:
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QDebugC1EOS_
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN16QDebugStateSaverD1Ev(%rip), %rax
	call	*%rax
	jmp	.L1330
.L1329:
	movq	%rax, %rbx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN16QDebugStateSaverD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB284:
	call	_Unwind_Resume
.LEHE284:
.L1330:
	movq	32(%rbp), %rax
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31524:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31524-.LLSDACSB31524
.LLSDACSB31524:
	.uleb128 .LEHB282-.LFB31524
	.uleb128 .LEHE282-.LEHB282
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB283-.LFB31524
	.uleb128 .LEHE283-.LEHB283
	.uleb128 .L1329-.LFB31524
	.uleb128 0
	.uleb128 .LEHB284-.LFB31524
	.uleb128 .LEHE284-.LEHB284
	.uleb128 0
	.uleb128 0
.LLSDACSE31524:
	.section	.text$_ZN9QtPrivate24printSequentialContainerI5QListI7QStringEEE6QDebugS4_PKcRKT_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZSt7forwardIM7QObjectFvvEEOT_RNSt16remove_referenceIS3_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIM7QObjectFvvEEOT_RNSt16remove_referenceIS3_E4typeE
	.def	_ZSt7forwardIM7QObjectFvvEEOT_RNSt16remove_referenceIS3_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIM7QObjectFvvEEOT_RNSt16remove_referenceIS3_E4typeE
_ZSt7forwardIM7QObjectFvvEEOT_RNSt16remove_referenceIS3_E4typeE:
.LFB31525:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIM12QLocalSocketFvvEM7QObjectFvvEEENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIM12QLocalSocketFvvEM7QObjectFvvEEENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_
_ZN9QtPrivateL18makeCallableObjectIM12QLocalSocketFvvEM7QObjectFvvEEENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_:
.LFB31526:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$0, -4(%rbp)
	movl	$32, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIM7QObjectFvvEEOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvEC1EOS3_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZ4mainENKUlvE0_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZ4mainENKUlvE0_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE
_ZSt7forwardIZZ4mainENKUlvE0_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE:
.LFB31527:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZZ4mainENKUlvE0_clEvEUlvE_E:
	.space 1
_ZSt13disjunction_vIJSt14is_convertibleIM9QIODeviceFvvEPKcESt7is_sameIS3_11QMetaMethodES0_IZZ4mainENKUlvE0_clEvEUlvE_S5_ES7_ISB_S8_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE
_ZN7QObject7connectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectESA_PKNS8_21ContextTypeForFunctorIT0_vE11ContextTypeEOSG_N2Qt14ConnectionTypeE:
.LFB31528:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -48(%rbp)
	movq	%rdx, -40(%rbp)
	movq	%r9, 56(%rbp)
	movl	$0, -12(%rbp)
	movl	$0, -16(%rbp)
	movq	$0, -8(%rbp)
	cmpl	$2, 72(%rbp)
	je	.L1338
	cmpl	$3, 72(%rbp)
	jne	.L1339
.L1338:
	call	_ZN9QtPrivate15ConnectionTypesINS_4ListIJEEELb1EE5typesEv
	movq	%rax, -8(%rbp)
.L1339:
	movq	$0, -24(%rbp)
	movq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZ4mainENKUlvE0_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_
	movq	%rax, %rcx
	movq	32(%rbp), %rax
	movq	56(%rbp), %r9
	leaq	-48(%rbp), %r10
	movq	40(%rbp), %rdx
	movq	__imp__ZN9QIODevice16staticMetaObjectE(%rip), %r8
	movq	%r8, 64(%rsp)
	movq	-8(%rbp), %r8
	movq	%r8, 56(%rsp)
	movl	72(%rbp), %r8d
	movl	%r8d, 48(%rsp)
	movq	%rcx, 40(%rsp)
	movq	-24(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%r10, %r8
	movq	%rax, %rcx
	movq	__imp__ZN7QObject11connectImplEPKS_PPvS1_S3_PN9QtPrivate15QSlotObjectBaseEN2Qt14ConnectionTypeEPKiPK11QMetaObject(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZ4mainEUlvE0_EOT_RNSt16remove_referenceIS1_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZ4mainEUlvE0_EOT_RNSt16remove_referenceIS1_E4typeE
_ZSt7forwardIZ4mainEUlvE0_EOT_RNSt16remove_referenceIS1_E4typeE:
.LFB31531:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZ4mainEUlvE0_E:
	.space 1
_ZSt13disjunction_vIJSt14is_convertibleIM12QLocalServerFvvEPKcESt7is_sameIS3_11QMetaMethodES0_IZ4mainEUlvE0_S5_ES7_ISA_S8_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM12QLocalServerFvvEZ4mainEUlvE0_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_PKNS7_21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_N2Qt14ConnectionTypeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM12QLocalServerFvvEZ4mainEUlvE0_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_PKNS7_21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_N2Qt14ConnectionTypeE
_ZN7QObject7connectIM12QLocalServerFvvEZ4mainEUlvE0_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_PKNS7_21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_N2Qt14ConnectionTypeE:
.LFB31532:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -48(%rbp)
	movq	%rdx, -40(%rbp)
	movq	%r9, 56(%rbp)
	movl	$0, -12(%rbp)
	movl	$0, -16(%rbp)
	movq	$0, -8(%rbp)
	cmpl	$2, 72(%rbp)
	je	.L1344
	cmpl	$3, 72(%rbp)
	jne	.L1345
.L1344:
	call	_ZN9QtPrivate15ConnectionTypesINS_4ListIJEEELb1EE5typesEv
	movq	%rax, -8(%rbp)
.L1345:
	movq	$0, -24(%rbp)
	movq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZ4mainEUlvE0_EOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIM12QLocalServerFvvEZ4mainEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_
	movq	%rax, %rcx
	movq	32(%rbp), %rax
	movq	56(%rbp), %r9
	leaq	-48(%rbp), %r10
	movq	40(%rbp), %rdx
	movq	__imp__ZN12QLocalServer16staticMetaObjectE(%rip), %r8
	movq	%r8, 64(%rsp)
	movq	-8(%rbp), %r8
	movq	%r8, 56(%rsp)
	movl	72(%rbp), %r8d
	movl	%r8d, 48(%rsp)
	movq	%rcx, 40(%rsp)
	movq	-24(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%r10, %r8
	movq	%rax, %rcx
	movq	__imp__ZN7QObject11connectImplEPKS_PPvS1_S3_PN9QtPrivate15QSlotObjectBaseEN2Qt14ConnectionTypeEPKiPK11QMetaObject(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE:
.LFB31535:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIPFvvEPKcESt7is_sameIS2_11QMetaMethodES0_IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_S4_ES6_ISC_S7_EEE:
	.space 1
	.text
	.def	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_
_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_:
.LFB31536:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movl	%edx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer10toDurationEi
	movq	%rax, %rcx
	movq	48(%rbp), %rdx
	movl	40(%rbp), %eax
	movq	%rbx, %r9
	movq	%rdx, %r8
	movl	%eax, %edx
	movq	__imp__ZN6QTimer14singleShotImplENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEEN2Qt9TimerTypeEPK7QObjectPN9QtPrivate15QSlotObjectBaseE(%rip), %rax
	call	*%rax
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS4_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS4_E4typeE
_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS4_E4typeE:
.LFB31538:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIPFvvEPKcESt7is_sameIS2_11QMetaMethodES0_IZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_S4_ES6_ISC_S7_EEE:
	.space 1
	.text
	.def	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_
_ZN6QTimer10singleShotIiZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOSA_:
.LFB31539:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movl	%edx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer10toDurationEi
	movq	%rax, %rcx
	movq	48(%rbp), %rdx
	movl	40(%rbp), %eax
	movq	%rbx, %r9
	movq	%rdx, %r8
	movl	%eax, %edx
	movq	__imp__ZN6QTimer14singleShotImplENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEEN2Qt9TimerTypeEPK7QObjectPN9QtPrivate15QSlotObjectBaseE(%rip), %rax
	call	*%rax
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E21_M_not_empty_functionIS6_EEbRKT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E21_M_not_empty_functionIS6_EEbRKT_
_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E21_M_not_empty_functionIS6_EEbRKT_:
.LFB31541:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
_ZSt7forwardIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE:
.LFB31542:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E15_M_init_functorIS6_EEvRSt9_Any_dataOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E15_M_init_functorIS6_EEvRSt9_Any_dataOT_
_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E15_M_init_functorIS6_EEvRSt9_Any_dataOT_:
.LFB31543:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movl	%ebx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_createIS6_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt16is_invocable_r_vIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEE:
	.byte	1
_ZSt24is_nothrow_invocable_r_vIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEE:
	.space 1
	.text
	.def	_ZNSt17_Function_handlerIFvvEZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_invokeERKSt9_Any_data;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt17_Function_handlerIFvvEZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_invokeERKSt9_Any_data
_ZNSt17_Function_handlerIFvvEZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_invokeERKSt9_Any_data:
.LFB31544:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rcx
	call	_ZSt10__invoke_rIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES8_E4typeEOS9_DpOSA_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt17_Function_handlerIFvvEZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS8_St18_Manager_operation;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt17_Function_handlerIFvvEZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS8_St18_Manager_operation
_ZNSt17_Function_handlerIFvvEZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS8_St18_Manager_operation:
.LFB31548:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movl	%r8d, 48(%rbp)
	movl	48(%rbp), %eax
	testl	%eax, %eax
	je	.L1361
	cmpl	$1, %eax
	je	.L1362
	jmp	.L1366
.L1361:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
	leaq	_ZTIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_(%rip), %rdx
	movq	%rdx, (%rax)
	jmp	.L1364
.L1362:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERT_v
	movq	%rbx, (%rax)
	jmp	.L1364
.L1366:
	movl	48(%rbp), %ecx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	%ecx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS8_St18_Manager_operation
.L1364:
	movl	$0, %eax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E21_M_not_empty_functionIS5_EEbRKT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E21_M_not_empty_functionIS5_EEbRKT_
_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E21_M_not_empty_functionIS5_EEbRKT_:
.LFB31549:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE
_ZSt7forwardIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE:
.LFB31550:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E15_M_init_functorIS5_EEvRSt9_Any_dataOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E15_M_init_functorIS5_EEvRSt9_Any_dataOT_
_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E15_M_init_functorIS5_EEvRSt9_Any_dataOT_:
.LFB31551:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movl	%ebx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_createIS5_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt16is_invocable_r_vIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEE:
	.byte	1
_ZSt24is_nothrow_invocable_r_vIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEE:
	.space 1
	.text
	.def	_ZNSt17_Function_handlerIFvvEZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_invokeERKSt9_Any_data;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt17_Function_handlerIFvvEZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_invokeERKSt9_Any_data
_ZNSt17_Function_handlerIFvvEZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_invokeERKSt9_Any_data:
.LFB31552:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rcx
	call	_ZSt10__invoke_rIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES7_E4typeEOS8_DpOS9_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt17_Function_handlerIFvvEZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_managerERSt9_Any_dataRKS7_St18_Manager_operation;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt17_Function_handlerIFvvEZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_managerERSt9_Any_dataRKS7_St18_Manager_operation
_ZNSt17_Function_handlerIFvvEZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_managerERSt9_Any_dataRKS7_St18_Manager_operation:
.LFB31555:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movl	%r8d, 48(%rbp)
	movl	48(%rbp), %eax
	testl	%eax, %eax
	je	.L1375
	cmpl	$1, %eax
	je	.L1376
	jmp	.L1380
.L1375:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
	leaq	_ZTIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_(%rip), %rdx
	movq	%rdx, (%rax)
	jmp	.L1378
.L1376:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERT_v
	movq	%rbx, (%rax)
	jmp	.L1378
.L1380:
	movl	48(%rbp), %ecx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	%ecx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_managerERSt9_Any_dataRKS7_St18_Manager_operation
.L1378:
	movl	$0, %eax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EOT_RNSt16remove_referenceIS4_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EOT_RNSt16remove_referenceIS4_E4typeE
_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EOT_RNSt16remove_referenceIS4_E4typeE:
.LFB31556:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_ESt8negationISt8is_finalIS4_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIM10MainWindowFvbEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSA_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIM10MainWindowFvbEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSA_
_ZN9QtPrivateL18makeCallableObjectIM10MainWindowFvbEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSA_:
.LFB31557:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$1, -4(%rbp)
	movl	$88, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvEC1EOS4_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS3_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS3_E4typeE
_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS3_E4typeE:
.LFB31558:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIPFvvEPKcESt7is_sameIS2_11QMetaMethodES0_IZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_S4_ES6_ISB_S7_EEE:
	.space 1
	.text
	.def	_ZN6QTimer10singleShotIiZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS9_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS9_
_ZN6QTimer10singleShotIiZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS9_:
.LFB31559:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movl	%edx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer10toDurationEi
	movq	%rax, %rcx
	movq	48(%rbp), %rdx
	movl	40(%rbp), %eax
	movq	%rbx, %r9
	movq	%rdx, %r8
	movl	%eax, %edx
	movq	__imp__ZN6QTimer14singleShotImplENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEEN2Qt9TimerTypeEPK7QObjectPN9QtPrivate15QSlotObjectBaseE(%rip), %rax
	call	*%rax
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E21_M_not_empty_functionIS4_EEbRKT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E21_M_not_empty_functionIS4_EEbRKT_
_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E21_M_not_empty_functionIS4_EEbRKT_:
.LFB31561:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE:
.LFB31562:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E15_M_init_functorIS4_EEvRSt9_Any_dataOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E15_M_init_functorIS4_EEvRSt9_Any_dataOT_
_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E15_M_init_functorIS4_EEvRSt9_Any_dataOT_:
.LFB31563:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movl	%ebx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_createIS4_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt16is_invocable_r_vIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEE:
	.byte	1
_ZSt24is_nothrow_invocable_r_vIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEE:
	.space 1
	.text
	.def	_ZNSt17_Function_handlerIFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_invokeERKSt9_Any_data;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt17_Function_handlerIFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_invokeERKSt9_Any_data
_ZNSt17_Function_handlerIFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_invokeERKSt9_Any_data:
.LFB31564:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rcx
	call	_ZSt10__invoke_rIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES6_E4typeEOS7_DpOS8_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt17_Function_handlerIFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS6_St18_Manager_operation;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt17_Function_handlerIFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS6_St18_Manager_operation
_ZNSt17_Function_handlerIFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS6_St18_Manager_operation:
.LFB31567:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movl	%r8d, 48(%rbp)
	movl	48(%rbp), %eax
	testl	%eax, %eax
	je	.L1396
	cmpl	$1, %eax
	je	.L1397
	jmp	.L1401
.L1396:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
	leaq	_ZTIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_(%rip), %rdx
	movq	%rdx, (%rax)
	jmp	.L1399
.L1397:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERT_v
	movq	%rbx, (%rax)
	jmp	.L1399
.L1401:
	movl	48(%rbp), %ecx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	%ecx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS6_St18_Manager_operation
.L1399:
	movl	$0, %eax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E21_M_not_empty_functionIS3_EEbRKT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E21_M_not_empty_functionIS3_EEbRKT_
_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E21_M_not_empty_functionIS3_EEbRKT_:
.LFB31568:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS3_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS3_E4typeE
_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS3_E4typeE:
.LFB31569:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E15_M_init_functorIS3_EEvRSt9_Any_dataOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E15_M_init_functorIS3_EEvRSt9_Any_dataOT_
_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E15_M_init_functorIS3_EEvRSt9_Any_dataOT_:
.LFB31570:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movl	%ebx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_createIS3_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt16is_invocable_r_vIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEE:
	.byte	1
_ZSt24is_nothrow_invocable_r_vIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEE:
	.space 1
	.text
	.def	_ZNSt17_Function_handlerIFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_invokeERKSt9_Any_data;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt17_Function_handlerIFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_invokeERKSt9_Any_data
_ZNSt17_Function_handlerIFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_invokeERKSt9_Any_data:
.LFB31571:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rcx
	call	_ZSt10__invoke_rIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES5_E4typeEOS6_DpOS7_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt17_Function_handlerIFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_managerERSt9_Any_dataRKS5_St18_Manager_operation;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt17_Function_handlerIFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_managerERSt9_Any_dataRKS5_St18_Manager_operation
_ZNSt17_Function_handlerIFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_managerERSt9_Any_dataRKS5_St18_Manager_operation:
.LFB31574:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movl	%r8d, 48(%rbp)
	movl	48(%rbp), %eax
	testl	%eax, %eax
	je	.L1410
	cmpl	$1, %eax
	je	.L1411
	jmp	.L1415
.L1410:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
	leaq	_ZTIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_(%rip), %rdx
	movq	%rdx, (%rax)
	jmp	.L1413
.L1411:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERT_v
	movq	%rbx, (%rax)
	jmp	.L1413
.L1415:
	movl	48(%rbp), %ecx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movl	%ecx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_managerERSt9_Any_dataRKS5_St18_Manager_operation
.L1413:
	movl	$0, %eax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZZ4mainENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZZ4mainENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE
_ZSt7forwardIZZ4mainENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE:
.LFB31575:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13disjunction_vIJSt14is_convertibleIPFvvEPKcESt7is_sameIS2_11QMetaMethodES0_IZZ4mainENKUlvE1_clEvEUlvE_S4_ES6_ISA_S7_EEE:
	.space 1
	.text
	.def	_ZN6QTimer10singleShotIiZZ4mainENKUlvE1_clEvEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN6QTimer10singleShotIiZZ4mainENKUlvE1_clEvEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_
_ZN6QTimer10singleShotIiZZ4mainENKUlvE1_clEvEUlvE_EEvT_N2Qt9TimerTypeEPKN9QtPrivate21ContextTypeForFunctorIT0_vE11ContextTypeEOS8_:
.LFB31576:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movl	%edx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZ4mainENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZ4mainENKUlvE1_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_
	movq	%rax, %rbx
	movl	32(%rbp), %eax
	movl	%eax, %ecx
	call	_ZN6QTimer10toDurationEi
	movq	%rax, %rcx
	movq	48(%rbp), %rdx
	movl	40(%rbp), %eax
	movq	%rbx, %r9
	movq	%rdx, %r8
	movl	%eax, %edx
	movq	__imp__ZN6QTimer14singleShotImplENSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEEN2Qt9TimerTypeEPK7QObjectPN9QtPrivate15QSlotObjectBaseE(%rip), %rax
	call	*%rax
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZ4mainEUlvE1_EOT_RNSt16remove_referenceIS1_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZ4mainEUlvE1_EOT_RNSt16remove_referenceIS1_E4typeE
_ZSt7forwardIZ4mainEUlvE1_EOT_RNSt16remove_referenceIS1_E4typeE:
.LFB31578:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZ4mainEUlvE1_E:
	.space 1
_ZSt13disjunction_vIJSt14is_convertibleIM16AsyncInitializerFvvEPKcESt7is_sameIS3_11QMetaMethodES0_IZ4mainEUlvE1_S5_ES7_ISA_S8_EEE:
	.space 1
	.text
	.def	_ZN7QObject7connectIM16AsyncInitializerFvvEZ4mainEUlvE1_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_PKNS7_21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_N2Qt14ConnectionTypeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN7QObject7connectIM16AsyncInitializerFvvEZ4mainEUlvE1_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_PKNS7_21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_N2Qt14ConnectionTypeE
_ZN7QObject7connectIM16AsyncInitializerFvvEZ4mainEUlvE1_EEN11QMetaObject10ConnectionEPKN9QtPrivate15FunctionPointerIT_E6ObjectES9_PKNS7_21ContextTypeForFunctorIT0_vE11ContextTypeEOSF_N2Qt14ConnectionTypeE:
.LFB31579:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, %rbx
	movq	(%rbx), %rax
	movq	8(%rbx), %rdx
	movq	%rax, -48(%rbp)
	movq	%rdx, -40(%rbp)
	movq	%r9, 56(%rbp)
	movl	$0, -12(%rbp)
	movl	$0, -16(%rbp)
	movq	$0, -8(%rbp)
	cmpl	$2, 72(%rbp)
	je	.L1422
	cmpl	$3, 72(%rbp)
	jne	.L1423
.L1422:
	call	_ZN9QtPrivate15ConnectionTypesINS_4ListIJEEELb1EE5typesEv
	movq	%rax, -8(%rbp)
.L1423:
	movq	$0, -24(%rbp)
	movq	64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZ4mainEUlvE1_EOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rcx
	call	_ZN9QtPrivateL18makeCallableObjectIM16AsyncInitializerFvvEZ4mainEUlvE1_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_
	movq	%rax, %rcx
	movq	32(%rbp), %rax
	movq	56(%rbp), %r9
	leaq	-48(%rbp), %r10
	movq	40(%rbp), %rdx
	movq	.refptr._ZN16AsyncInitializer16staticMetaObjectE(%rip), %r8
	movq	%r8, 64(%rsp)
	movq	-8(%rbp), %r8
	movq	%r8, 56(%rsp)
	movl	72(%rbp), %r8d
	movl	%r8d, 48(%rsp)
	movq	%rcx, 40(%rsp)
	movq	-24(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movq	%r10, %r8
	movq	%rax, %rcx
	movq	__imp__ZN7QObject11connectImplEPKS_PPvS1_S3_PN9QtPrivate15QSlotObjectBaseEN2Qt14ConnectionTypeEPKiPK11QMetaObject(%rip), %rax
	call	*%rax
	movq	32(%rbp), %rax
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt9__advanceIPKcxEvRT_T0_St26random_access_iterator_tag,"x"
	.linkonce discard
	.globl	_ZSt9__advanceIPKcxEvRT_T0_St26random_access_iterator_tag
	.def	_ZSt9__advanceIPKcxEvRT_T0_St26random_access_iterator_tag;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt9__advanceIPKcxEvRT_T0_St26random_access_iterator_tag
_ZSt9__advanceIPKcxEvRT_T0_St26random_access_iterator_tag:
.LFB31681:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rdx
	movq	24(%rbp), %rax
	addq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt10__exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_,"x"
	.linkonce discard
	.globl	_ZSt10__exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_
	.def	_ZSt10__exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt10__exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_
_ZSt10__exchangeIP15QTypedArrayDataIcEDnET_RS3_OT0_:
.LFB31682:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRP15QTypedArrayDataIcEEONSt16remove_referenceIT_E4typeEOS5_
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt10__exchangeIPcDnET_RS1_OT0_,"x"
	.linkonce discard
	.globl	_ZSt10__exchangeIPcDnET_RS1_OT0_
	.def	_ZSt10__exchangeIPcDnET_RS1_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt10__exchangeIPcDnET_RS1_OT0_
_ZSt10__exchangeIPcDnET_RS1_OT0_:
.LFB31683:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRPcEONSt16remove_referenceIT_E4typeEOS3_
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt10__exchangeIxiET_RS0_OT0_,"x"
	.linkonce discard
	.globl	_ZSt10__exchangeIxiET_RS0_OT0_
	.def	_ZSt10__exchangeIxiET_RS0_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt10__exchangeIxiET_RS0_OT0_
_ZSt10__exchangeIxiET_RS0_OT0_:
.LFB31684:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE
	movl	(%rax), %eax
	movslq	%eax, %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIK5QCharEEbPT_x,"x"
	.linkonce discard
	.globl	_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIK5QCharEEbPT_x
	.def	_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIK5QCharEEbPT_x;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIK5QCharEEbPT_x
_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIK5QCharEEbPT_x:
.LFB31686:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	call	_ZN3q2021is_constant_evaluatedEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L1433
	movl	$0, %eax
	jmp	.L1434
.L1433:
	movl	$0, %eax
.L1434:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_,"x"
	.linkonce discard
	.globl	_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
	.def	_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_:
.LFB31687:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt10__exchangeIPDsDnET_RS1_OT0_,"x"
	.linkonce discard
	.globl	_ZSt10__exchangeIPDsDnET_RS1_OT0_
	.def	_ZSt10__exchangeIPDsDnET_RS1_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt10__exchangeIPDsDnET_RS1_OT0_
_ZSt10__exchangeIPDsDnET_RS1_OT0_:
.LFB31688:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRPDsEONSt16remove_referenceIT_E4typeEOS3_
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	movq	16(%rbp), %rax
	movq	$0, (%rax)
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIKcEEbPT_x,"x"
	.linkonce discard
	.globl	_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIKcEEbPT_x
	.def	_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIKcEEbPT_x;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIKcEEbPT_x
_ZN14QAnyStringView29isAsciiOnlyCharsAtCompileTimeIKcEEbPT_x:
.LFB31690:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	call	_ZN3q2021is_constant_evaluatedEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L1440
	movl	$0, %eax
	jmp	.L1441
.L1440:
	movq	$0, -8(%rbp)
	jmp	.L1442
.L1444:
	movq	-8(%rbp), %rdx
	movq	16(%rbp), %rax
	addq	%rdx, %rax
	movzbl	(%rax), %eax
	testb	%al, %al
	jns	.L1443
	movl	$0, %eax
	jmp	.L1441
.L1443:
	addq	$1, -8(%rbp)
.L1442:
	movq	-8(%rbp), %rax
	cmpq	24(%rbp), %rax
	jl	.L1444
	movl	$1, %eax
.L1441:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt7destroyIP7QStringEvT_S2_,"x"
	.linkonce discard
	.globl	_ZSt7destroyIP7QStringEvT_S2_
	.def	_ZSt7destroyIP7QStringEvT_S2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7destroyIP7QStringEvT_S2_
_ZSt7destroyIP7QStringEvT_S2_:
.LFB31695:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt8_DestroyIP7QStringEvT_S2_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1EEEES4_RKNS1_IT_T0_EE,"x"
	.linkonce discard
	.globl	_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1EEEES4_RKNS1_IT_T0_EE
	.def	_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1EEEES4_RKNS1_IT_T0_EE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1EEEES4_RKNS1_IT_T0_EE
_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1EEEES4_RKNS1_IT_T0_EE:
.LFB31696:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1EEE5countEv
	imulq	$1000000000, %rax, %rax
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxvEERKT_
	movq	-16(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRPN6QDebug6StreamEEONSt16remove_referenceIT_E4typeEOS5_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRPN6QDebug6StreamEEONSt16remove_referenceIT_E4typeEOS5_
	.def	_ZSt4moveIRPN6QDebug6StreamEEONSt16remove_referenceIT_E4typeEOS5_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRPN6QDebug6StreamEEONSt16remove_referenceIT_E4typeEOS5_
_ZSt4moveIRPN6QDebug6StreamEEONSt16remove_referenceIT_E4typeEOS5_:
.LFB31726:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1000EEEES4_RKNS1_IT_T0_EE,"x"
	.linkonce discard
	.globl	_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1000EEEES4_RKNS1_IT_T0_EE
	.def	_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1000EEEES4_RKNS1_IT_T0_EE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1000EEEES4_RKNS1_IT_T0_EE
_ZNSt6chrono20__duration_cast_implINS_8durationIxSt5ratioILx1ELx1000000000EEEES2_ILx1000000ELx1EExLb0ELb1EE6__castIxS2_ILx1ELx1000EEEES4_RKNS1_IT_T0_EE:
.LFB31757:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt6chrono8durationIxSt5ratioILx1ELx1000EEE5countEv
	imulq	$1000000, %rax, %rax
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rdx
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt6chrono8durationIxSt5ratioILx1ELx1000000000EEEC1IxvEERKT_
	movq	-16(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN15QTypedArrayDataI7QStringE8allocateExN10QArrayData16AllocationOptionE,"x"
	.linkonce discard
	.globl	_ZN15QTypedArrayDataI7QStringE8allocateExN10QArrayData16AllocationOptionE
	.def	_ZN15QTypedArrayDataI7QStringE8allocateExN10QArrayData16AllocationOptionE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN15QTypedArrayDataI7QStringE8allocateExN10QArrayData16AllocationOptionE
_ZN15QTypedArrayDataI7QStringE8allocateExN10QArrayData16AllocationOptionE:
.LFB31792:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$80, %rsp
	.seh_stackalloc	80
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movl	%r8d, 32(%rbp)
	movq	24(%rbp), %rcx
	leaq	-32(%rbp), %rax
	movl	32(%rbp), %edx
	movl	%edx, 32(%rsp)
	movq	%rcx, %r9
	movl	$16, %r8d
	movl	$24, %edx
	movq	%rax, %rcx
	movq	__imp__ZN10QArrayData8allocateEPPS_xxxNS_16AllocationOptionE(%rip), %rax
	call	*%rax
	movq	%rax, -8(%rbp)
	movq	-32(%rbp), %rax
	movq	%rax, -24(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rcx
	leaq	-24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNSt4pairIP15QTypedArrayDataI7QStringEPS1_EC1IS3_S4_Lb1EEEOT_OT0_
	movq	16(%rbp), %rax
	addq	$80, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv
	.def	_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv
_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv:
.LFB31801:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	jne	.L1455
	movl	$0, %edx
	jmp	.L1456
.L1455:
	movq	32(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK10QArrayData22constAllocatedCapacityEv
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv
	subq	%rax, %rbx
	movq	%rbx, %rdx
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	subq	%rax, %rdx
.L1456:
	movq	%rdx, %rax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE22constAllocatedCapacityEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE22constAllocatedCapacityEv
	.def	_ZNK17QArrayDataPointerI7QStringE22constAllocatedCapacityEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE22constAllocatedCapacityEv
_ZNK17QArrayDataPointerI7QStringE22constAllocatedCapacityEv:
.LFB31802:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1458
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZNK10QArrayData22constAllocatedCapacityEv
	jmp	.L1460
.L1458:
	movl	$0, %eax
.L1460:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN15QTypedArrayDataI7QStringE9dataStartEP10QArrayDatax,"x"
	.linkonce discard
	.globl	_ZN15QTypedArrayDataI7QStringE9dataStartEP10QArrayDatax
	.def	_ZN15QTypedArrayDataI7QStringE9dataStartEP10QArrayDatax;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN15QTypedArrayDataI7QStringE9dataStartEP10QArrayDatax
_ZN15QTypedArrayDataI7QStringE9dataStartEP10QArrayDatax:
.LFB31803:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rdx
	movq	24(%rbp), %rax
	addq	%rdx, %rax
	leaq	15(%rax), %rdx
	movq	24(%rbp), %rax
	negq	%rax
	andq	%rdx, %rax
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z11qt_ptr_swapI15QTypedArrayDataI7QStringEEvRPT_S5_,"x"
	.linkonce discard
	.globl	_Z11qt_ptr_swapI15QTypedArrayDataI7QStringEEvRPT_S5_
	.def	_Z11qt_ptr_swapI15QTypedArrayDataI7QStringEEvRPT_S5_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z11qt_ptr_swapI15QTypedArrayDataI7QStringEEvRPT_S5_
_Z11qt_ptr_swapI15QTypedArrayDataI7QStringEEvRPT_S5_:
.LFB31804:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	24(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rdx, (%rax)
	nop
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_Z11qt_ptr_swapI7QStringEvRPT_S3_,"x"
	.linkonce discard
	.globl	_Z11qt_ptr_swapI7QStringEvRPT_S3_
	.def	_Z11qt_ptr_swapI7QStringEvRPT_S3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z11qt_ptr_swapI7QStringEvRPT_S3_
_Z11qt_ptr_swapI7QStringEvRPT_S3_:
.LFB31805:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	24(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rdx, (%rax)
	nop
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE4dataEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE4dataEv
	.def	_ZNK17QArrayDataPointerI7QStringE4dataEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE4dataEv
_ZNK17QArrayDataPointerI7QStringE4dataEv:
.LFB31806:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJRKS1_EEEvxDpOT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJRKS1_EEEvxDpOT_
	.def	_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJRKS1_EEEvxDpOT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJRKS1_EEEvxDpOT_
_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJRKS1_EEEvxDpOT_:
.LFB31807:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE11needsDetachEv
	movb	%al, -1(%rbp)
	movzbl	-1(%rbp), %eax
	xorl	$1, %eax
	testb	%al, %al
	je	.L1468
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	cmpq	%rax, 40(%rbp)
	jne	.L1469
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv
	testq	%rax, %rax
	je	.L1469
	movl	$1, %eax
	jmp	.L1470
.L1469:
	movl	$0, %eax
.L1470:
	testb	%al, %al
	je	.L1471
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE3endEv
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN7QStringC1ERKS_
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	leaq	1(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 16(%rax)
	jmp	.L1467
.L1471:
	cmpq	$0, 40(%rbp)
	jne	.L1473
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv
	testq	%rax, %rax
	je	.L1473
	movl	$1, %eax
	jmp	.L1474
.L1473:
	movl	$0, %eax
.L1474:
	testb	%al, %al
	je	.L1468
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	subq	$24, %rax
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN7QStringC1ERKS_
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	leaq	-24(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	leaq	1(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 16(%rax)
	jmp	.L1467
.L1468:
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRK7QStringEOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rdx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	testq	%rax, %rax
	je	.L1475
	cmpq	$0, 40(%rbp)
	jne	.L1475
	movl	$1, %eax
	jmp	.L1476
.L1475:
	movl	$0, %eax
.L1476:
	movb	%al, -2(%rbp)
	cmpb	$0, -2(%rbp)
	je	.L1477
	movl	$1, %eax
	jmp	.L1478
.L1477:
	movl	$0, %eax
.L1478:
	movl	%eax, -8(%rbp)
	movq	32(%rbp), %rax
	movl	-8(%rbp), %edx
	movq	$0, 32(%rsp)
	movl	$0, %r9d
	movl	$1, %r8d
	movq	%rax, %rcx
.LEHB285:
	call	_ZN17QArrayDataPointerI7QStringE13detachAndGrowEN10QArrayData14GrowthPositionExPPKS0_PS1_
.LEHE285:
	cmpb	$0, -2(%rbp)
	je	.L1479
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	subq	$24, %rax
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN7QStringC1EOS_
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	leaq	-24(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	leaq	1(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 16(%rax)
	jmp	.L1480
.L1479:
	movq	32(%rbp), %rdx
	movq	40(%rbp), %rcx
	leaq	-48(%rbp), %rax
	movl	$1, %r9d
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterC1EP17QArrayDataPointerIS1_Exx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
.LEHB286:
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter9insertOneEOS1_
.LEHE286:
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterD1Ev
.L1480:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L1467
.L1485:
	movq	%rax, %rbx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterD1Ev
	jmp	.L1483
.L1484:
	movq	%rax, %rbx
.L1483:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB287:
	call	_Unwind_Resume
	nop
.LEHE287:
.L1467:
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA31807:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE31807-.LLSDACSB31807
.LLSDACSB31807:
	.uleb128 .LEHB285-.LFB31807
	.uleb128 .LEHE285-.LEHB285
	.uleb128 .L1484-.LFB31807
	.uleb128 0
	.uleb128 .LEHB286-.LFB31807
	.uleb128 .LEHE286-.LEHB286
	.uleb128 .L1485-.LFB31807
	.uleb128 0
	.uleb128 .LEHB287-.LFB31807
	.uleb128 .LEHE287-.LEHB287
	.uleb128 0
	.uleb128 0
.LLSDACSE31807:
	.section	.text$_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJRKS1_EEEvxDpOT_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZN5QListI7QStringE3endEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringE3endEv
	.def	_ZN5QListI7QStringE3endEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringE3endEv
_ZN5QListI7QStringE3endEv:
.LFB31808:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE6detachEv
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEptEv
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE3endEv
	movq	%rax, %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE8iteratorC1EPS0_
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK5QListI7QStringE8iteratormiIiEENSt9enable_ifIX13is_integral_vIT_EES2_E4typeES5_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK5QListI7QStringE8iteratormiIiEENSt9enable_ifIX13is_integral_vIT_EES2_E4typeES5_
	.def	_ZNK5QListI7QStringE8iteratormiIiEENSt9enable_ifIX13is_integral_vIT_EES2_E4typeES5_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK5QListI7QStringE8iteratormiIiEENSt9enable_ifIX13is_integral_vIT_EES2_E4typeES5_
_ZNK5QListI7QStringE8iteratormiIiEENSt9enable_ifIX13is_integral_vIT_EES2_E4typeES5_:
.LFB31809:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rcx
	movl	24(%rbp), %eax
	movslq	%eax, %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	negq	%rax
	leaq	(%rcx,%rax), %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE8iteratorC1EPS0_
	movq	-8(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK5QListI7QStringE8iteratordeEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK5QListI7QStringE8iteratordeEv
	.def	_ZNK5QListI7QStringE8iteratordeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK5QListI7QStringE8iteratordeEv
_ZNK5QListI7QStringE8iteratordeEv:
.LFB31810:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
	.def	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v:
.LFB31947:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate24QEqualityOperatorForTypeI8QVariantLb1EE6equalsEPKNS_18QMetaTypeInterfaceEPKvS7_,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate24QEqualityOperatorForTypeI8QVariantLb1EE6equalsEPKNS_18QMetaTypeInterfaceEPKvS7_
	.def	_ZN9QtPrivate24QEqualityOperatorForTypeI8QVariantLb1EE6equalsEPKNS_18QMetaTypeInterfaceEPKvS7_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate24QEqualityOperatorForTypeI8QVariantLb1EE6equalsEPKNS_18QMetaTypeInterfaceEPKvS7_
_ZN9QtPrivate24QEqualityOperatorForTypeI8QVariantLb1EE6equalsEPKNS_18QMetaTypeInterfaceEPKvS7_:
.LFB31980:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZeqRK8QVariantS1_
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate27QDebugStreamOperatorForTypeI8QVariantLb1EE11debugStreamEPKNS_18QMetaTypeInterfaceER6QDebugPKv,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate27QDebugStreamOperatorForTypeI8QVariantLb1EE11debugStreamEPKNS_18QMetaTypeInterfaceER6QDebugPKv
	.def	_ZN9QtPrivate27QDebugStreamOperatorForTypeI8QVariantLb1EE11debugStreamEPKNS_18QMetaTypeInterfaceER6QDebugPKv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate27QDebugStreamOperatorForTypeI8QVariantLb1EE11debugStreamEPKNS_18QMetaTypeInterfaceER6QDebugPKv
_ZN9QtPrivate27QDebugStreamOperatorForTypeI8QVariantLb1EE11debugStreamEPKNS_18QMetaTypeInterfaceER6QDebugPKv:
.LFB31981:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	leaq	-8(%rbp), %rax
	movq	32(%rbp), %rcx
	movq	24(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZlsI8QVariantENSt9enable_ifIX9is_same_vIT_S0_EE6QDebugE4typeERKS3_RKS2_
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE13dataStreamOutEPKNS_18QMetaTypeInterfaceER11QDataStreamPKv,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE13dataStreamOutEPKNS_18QMetaTypeInterfaceER11QDataStreamPKv
	.def	_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE13dataStreamOutEPKNS_18QMetaTypeInterfaceER11QDataStreamPKv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE13dataStreamOutEPKNS_18QMetaTypeInterfaceER11QDataStreamPKv
_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE13dataStreamOutEPKNS_18QMetaTypeInterfaceER11QDataStreamPKv:
.LFB31982:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZlsR11QDataStreamRK8QVariant(%rip), %rax
	call	*%rax
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE12dataStreamInEPKNS_18QMetaTypeInterfaceER11QDataStreamPv,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE12dataStreamInEPKNS_18QMetaTypeInterfaceER11QDataStreamPv
	.def	_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE12dataStreamInEPKNS_18QMetaTypeInterfaceER11QDataStreamPv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE12dataStreamInEPKNS_18QMetaTypeInterfaceER11QDataStreamPv
_ZN9QtPrivate26QDataStreamOperatorForTypeI8QVariantLb1EE12dataStreamInEPKNS_18QMetaTypeInterfaceER11QDataStreamPv:
.LFB31983:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZrsR11QDataStreamR8QVariant(%rip), %rax
	call	*%rax
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE11pointerMaskEv,"x"
	.linkonce discard
	.globl	_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE11pointerMaskEv
	.def	_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE11pointerMaskEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE11pointerMaskEv
_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE11pointerMaskEv:
.LFB32015:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	call	_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE7tagMaskEv
	notq	%rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_
	.def	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_
_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2ISaIvEJbEEESt20_Sp_alloc_shared_tagIT_EDpOT0_:
.LFB32067:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	32(%rbp), %rax
	movq	$0, (%rax)
	movq	32(%rbp), %rax
	leaq	8(%rax), %rbx
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	40(%rbp), %rcx
	movq	%rdx, %r9
	movq	%rcx, %r8
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1IbSaIvEJbEEERPT_St20_Sp_alloc_shared_tagIT0_EDpOT1_
	movq	32(%rbp), %rax
	movq	(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE31_M_enable_shared_from_this_withIbbEENSt9enable_ifIXntsrNS2_15__has_esft_baseIT0_vEE5valueEvE4typeEPT_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE3getEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE3getEv
	.def	_ZNKSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE3getEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE3getEv
_ZNKSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE3getEv:
.LFB32069:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C2EOS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C2EOS7_
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C2EOS7_:
.LFB32074:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	40(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbEC1EOS0_
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	40(%rbp), %rdx
	addq	$16, %rdx
	movq	%rax, %rcx
.LEHB288:
	call	_ZNSt8functionIFvvEEC1ERKS1_
.LEHE288:
	jmp	.L1507
.L1506:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB289:
	call	_Unwind_Resume
	nop
.LEHE289:
.L1507:
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32074:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32074-.LLSDACSB32074
.LLSDACSB32074:
	.uleb128 .LEHB288-.LFB32074
	.uleb128 .LEHE288-.LEHB288
	.uleb128 .L1506-.LFB32074
	.uleb128 0
	.uleb128 .LEHB289-.LFB32074
	.uleb128 .LEHE289-.LEHB289
	.uleb128 0
	.uleb128 0
.LLSDACSE32074:
	.text
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C1EOS7_;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C1EOS7_,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C2EOS7_
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C2EOS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C2EOS7_
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C2EOS7_:
.LFB32076:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, (%rax)
	movq	40(%rbp), %rax
	movq	8(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	40(%rbp), %rdx
	addq	$16, %rdx
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbEC1EOS0_
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	40(%rbp), %rdx
	addq	$32, %rdx
	movq	%rax, %rcx
.LEHB290:
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C1EOS7_
.LEHE290:
	jmp	.L1511
.L1510:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB291:
	call	_Unwind_Resume
	nop
.LEHE291:
.L1511:
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32076:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32076-.LLSDACSB32076
.LLSDACSB32076:
	.uleb128 .LEHB290-.LFB32076
	.uleb128 .LEHE290-.LEHB290
	.uleb128 .L1510-.LFB32076
	.uleb128 0
	.uleb128 .LEHB291-.LFB32076
	.uleb128 .LEHE291-.LEHB291
	.uleb128 0
	.uleb128 0
.LLSDACSE32076:
	.text
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C1EOS7_;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C1EOS7_,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C2EOS7_
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_C2EOS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_C2EOS7_
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_C2EOS7_:
.LFB32078:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE0_C1EOS7_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_C1EOS7_;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_C1EOS7_,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_C2EOS7_
	.align 2
	.def	_ZN9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_vED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_vED2Ev
_ZN9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_vED2Ev:
.LFB32081:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvEC2EOS9_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvEC2EOS9_
_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvEC2EOS9_:
.LFB32083:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	32(%rbp), %rax
	leaq	16(%rax), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EONSt16remove_referenceIT_E4typeEOSB_
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB292:
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlbE_C1EOS7_
.LEHE292:
	jmp	.L1517
.L1516:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB293:
	call	_Unwind_Resume
	nop
.LEHE293:
.L1517:
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32083:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32083-.LLSDACSB32083
.LLSDACSB32083:
	.uleb128 .LEHB292-.LFB32083
	.uleb128 .LEHE292-.LEHB292
	.uleb128 .L1516-.LFB32083
	.uleb128 0
	.uleb128 .LEHB293-.LFB32083
	.uleb128 .LEHE293-.LEHB293
	.uleb128 0
	.uleb128 0
.LLSDACSE32083:
	.text
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvEC1EOS9_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvEC1EOS9_,_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvEC2EOS9_
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_ESt8negationISt8is_finalIS9_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIPFvvEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIS1_EEUlvE1_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSD_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIPFvvEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIS1_EEUlvE1_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSD_
_ZN9QtPrivateL18makeCallableObjectIPFvvEZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIS1_EEUlvE1_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOSD_:
.LFB32085:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 48(%rbp)
	movl	$0, -4(%rbp)
	movl	$112, %ecx
.LEHB294:
	call	_Znwy
.LEHE294:
	movq	%rax, %rbx
	movl	$1, %edi
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EOT_RNSt16remove_referenceIS9_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB295:
	call	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvEC1EOS9_
.LEHE295:
	movq	%rbx, %rax
	jmp	.L1523
.L1522:
	movq	%rax, %rsi
	testb	%dil, %dil
	je	.L1521
	movl	$112, %edx
	movq	%rbx, %rcx
	call	_ZdlPvy
.L1521:
	movq	%rsi, %rax
	movq	%rax, %rcx
.LEHB296:
	call	_Unwind_Resume
.LEHE296:
.L1523:
	addq	$56, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32085:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32085-.LLSDACSB32085
.LLSDACSB32085:
	.uleb128 .LEHB294-.LFB32085
	.uleb128 .LEHE294-.LEHB294
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB295-.LFB32085
	.uleb128 .LEHE295-.LEHB295
	.uleb128 .L1522-.LFB32085
	.uleb128 0
	.uleb128 .LEHB296-.LFB32085
	.uleb128 .LEHE296-.LEHB296
	.uleb128 0
	.uleb128 0
.LLSDACSE32085:
	.text
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_ESt8negationISt8is_finalIS4_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIPFvvEZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIPFvvEZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_
_ZN9QtPrivateL18makeCallableObjectIPFvvEZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_:
.LFB32086:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$0, -4(%rbp)
	movl	$24, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvEC1EOS4_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringE11emplaceBackIJS0_EEERS0_DpOT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringE11emplaceBackIJS0_EEERS0_DpOT_
	.def	_ZN5QListI7QStringE11emplaceBackIJS0_EEERS0_DpOT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringE11emplaceBackIJS0_EEERS0_DpOT_
_ZN5QListI7QStringE11emplaceBackIJS0_EEERS0_DpOT_:
.LFB32087:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$48, %rsp
	.seh_stackalloc	48
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEptEv
	movq	%rax, %rsi
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEptEv
	movq	16(%rax), %rax
	movq	%rbx, %r8
	movq	%rax, %rdx
	movq	%rsi, %rcx
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJS1_EEEvxDpOT_
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN5QListI7QStringE3endEv
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rax
	movl	$1, %edx
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE8iteratormiIiEENSt9enable_ifIX13is_integral_vIT_EES2_E4typeES5_
	movq	%rax, -16(%rbp)
	leaq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK5QListI7QStringE8iteratordeEv
	addq	$48, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate15ConnectionTypesINS_4ListIJN16QCoreApplication14QPrivateSignalEEEELb0EE5typesEv,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate15ConnectionTypesINS_4ListIJN16QCoreApplication14QPrivateSignalEEEELb0EE5typesEv
	.def	_ZN9QtPrivate15ConnectionTypesINS_4ListIJN16QCoreApplication14QPrivateSignalEEEELb0EE5typesEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15ConnectionTypesINS_4ListIJN16QCoreApplication14QPrivateSignalEEEELb0EE5typesEv
_ZN9QtPrivate15ConnectionTypesINS_4ListIJN16QCoreApplication14QPrivateSignalEEEELb0EE5typesEv:
.LFB32088:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZ4mainEUlvE_ESt8negationISt8is_finalIS1_EEEE:
	.byte	1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_
_ZN9QtPrivateL18makeCallableObjectIM16QCoreApplicationFvNS1_14QPrivateSignalEEZ4mainEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_:
.LFB32089:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 48(%rbp)
	movl	$0, -4(%rbp)
	movl	$16, %ecx
.LEHB297:
	call	_Znwy
.LEHE297:
	movq	%rax, %rbx
	movl	$1, %edi
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZ4mainEUlvE_EOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB298:
	call	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvEC1EOS1_
.LEHE298:
	movq	%rbx, %rax
	jmp	.L1535
.L1534:
	movq	%rax, %rsi
	testb	%dil, %dil
	je	.L1533
	movl	$16, %edx
	movq	%rbx, %rcx
	call	_ZdlPvy
.L1533:
	movq	%rsi, %rax
	movq	%rax, %rcx
.LEHB299:
	call	_Unwind_Resume
.LEHE299:
.L1535:
	addq	$56, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32089:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32089-.LLSDACSB32089
.LLSDACSB32089:
	.uleb128 .LEHB297-.LFB32089
	.uleb128 .LEHE297-.LEHB297
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB298-.LFB32089
	.uleb128 .LEHE298-.LEHB298
	.uleb128 .L1534-.LFB32089
	.uleb128 0
	.uleb128 .LEHB299-.LFB32089
	.uleb128 .LEHE299-.LEHB299
	.uleb128 0
	.uleb128 0
.LLSDACSE32089:
	.text
	.seh_endproc
	.section	.text$_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvEC1EOS3_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvEC1EOS3_
	.def	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvEC1EOS3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvEC1EOS3_
_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvEC1EOS3_:
.LFB32093:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEPS1_PPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRM7QObjectFvvEEONSt16remove_referenceIT_E4typeEOS5_
	movq	16(%rbp), %rcx
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, 16(%rcx)
	movq	%rdx, 24(%rcx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZZ4mainENKUlvE0_clEvEUlvE_ESt8negationISt8is_finalIS2_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_
_ZN9QtPrivateL18makeCallableObjectIM9QIODeviceFvvEZZ4mainENKUlvE0_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_:
.LFB32094:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$0, -4(%rbp)
	movl	$32, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZ4mainENKUlvE0_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvEC1EOS2_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZ4mainEUlvE0_ESt8negationISt8is_finalIS1_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIM12QLocalServerFvvEZ4mainEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIM12QLocalServerFvvEZ4mainEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_
_ZN9QtPrivateL18makeCallableObjectIM12QLocalServerFvvEZ4mainEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_:
.LFB32095:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$0, -4(%rbp)
	movl	$32, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZ4mainEUlvE0_EOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvEC1EOS1_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_ESt8negationISt8is_finalIS4_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_
_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_:
.LFB32096:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$0, -4(%rbp)
	movl	$48, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvEC1EOS4_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_ESt8negationISt8is_finalIS4_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_
_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS9_:
.LFB32097:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$0, -4(%rbp)
	movl	$48, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC1EOS4_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_createIS6_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_createIS6_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_createIS6_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE:
.LFB32098:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	movq	%rax, %rdx
	movl	$8, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
	movq	(%rax), %rax
	movq	%rax, (%rbx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data:
.LFB32099:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt9_Any_data9_M_accessIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERKT_v
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt11__addressofIKZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EPT_RS7_
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt10__invoke_rIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES8_E4typeEOS9_DpOSA_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt10__invoke_rIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES8_E4typeEOS9_DpOSA_
_ZSt10__invoke_rIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES8_E4typeEOS9_DpOSA_:
.LFB32100:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE
	movq	%rax, %rdx
	movl	%ebx, %ecx
	call	_ZSt13__invoke_implIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEET_St14__invoke_otherOT0_DpOT1_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNSt9_Any_data9_M_accessIPZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessIPZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERT_v
_ZNSt9_Any_data9_M_accessIPZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERT_v:
.LFB32101:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS8_St18_Manager_operation;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS8_St18_Manager_operation
_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS8_St18_Manager_operation:
.LFB32102:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movl	%r8d, 48(%rbp)
	movl	48(%rbp), %eax
	cmpl	$3, %eax
	je	.L1552
	cmpl	$3, %eax
	jg	.L1553
	cmpl	$2, %eax
	je	.L1554
	cmpl	$2, %eax
	jg	.L1553
	testl	%eax, %eax
	je	.L1555
	cmpl	$1, %eax
	je	.L1556
	jmp	.L1553
.L1555:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
	leaq	_ZTIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_(%rip), %rdx
	movq	%rdx, (%rax)
	jmp	.L1553
.L1556:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERT_v
	movq	%rbx, (%rax)
	jmp	.L1553
.L1554:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E15_M_init_functorIRKS6_EEvRSt9_Any_dataOT_
	jmp	.L1553
.L1552:
	movq	32(%rbp), %rax
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE
	nop
.L1553:
	movl	$0, %eax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_createIS5_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_createIS5_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_createIS5_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE:
.LFB32103:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	movq	%rax, %rdx
	movl	$16, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, (%rbx)
	movq	%rdx, 8(%rbx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E14_M_get_pointerERKSt9_Any_data;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E14_M_get_pointerERKSt9_Any_data
_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E14_M_get_pointerERKSt9_Any_data:
.LFB32104:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt9_Any_data9_M_accessIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERKT_v
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt11__addressofIKZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EPT_RS6_
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt10__invoke_rIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES7_E4typeEOS8_DpOS9_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt10__invoke_rIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES7_E4typeEOS8_DpOS9_
_ZSt10__invoke_rIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES7_E4typeEOS8_DpOS9_:
.LFB32105:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
	movq	%rax, %rdx
	movl	%ebx, %ecx
	call	_ZSt13__invoke_implIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEET_St14__invoke_otherOT0_DpOT1_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNSt9_Any_data9_M_accessIPZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessIPZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERT_v
_ZNSt9_Any_data9_M_accessIPZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERT_v:
.LFB32106:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_managerERSt9_Any_dataRKS7_St18_Manager_operation;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_managerERSt9_Any_dataRKS7_St18_Manager_operation
_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_managerERSt9_Any_dataRKS7_St18_Manager_operation:
.LFB32107:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movl	%r8d, 48(%rbp)
	movl	48(%rbp), %eax
	cmpl	$3, %eax
	je	.L1565
	cmpl	$3, %eax
	jg	.L1566
	cmpl	$2, %eax
	je	.L1567
	cmpl	$2, %eax
	jg	.L1566
	testl	%eax, %eax
	je	.L1568
	cmpl	$1, %eax
	je	.L1569
	jmp	.L1566
.L1568:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
	leaq	_ZTIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_(%rip), %rdx
	movq	%rdx, (%rax)
	jmp	.L1566
.L1569:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERT_v
	movq	%rbx, (%rax)
	jmp	.L1566
.L1567:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E15_M_init_functorIRKS5_EEvRSt9_Any_dataOT_
	jmp	.L1566
.L1565:
	movq	32(%rbp), %rax
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE
	nop
.L1566:
	movl	$0, %eax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_C2EOS2_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_C2EOS2_
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_C2EOS2_:
.LFB32110:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	24(%rbp), %rdx
	addq	$8, %rdx
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C1ERKS1_
	movq	16(%rbp), %rax
	leaq	64(%rax), %rdx
	movq	24(%rbp), %rax
	movq	64(%rax), %rax
	movq	%rax, (%rdx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_C1EOS2_;	.scl	3;	.type	32;	.endef
	.set	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_C1EOS2_,_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_C2EOS2_
	.align 2
	.def	_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_vED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_vED2Ev
_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_vED2Ev:
.LFB32113:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvEC2EOS4_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvEC2EOS4_
_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvEC2EOS4_:
.LFB32115:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	32(%rbp), %rax
	leaq	16(%rax), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EONSt16remove_referenceIT_E4typeEOS6_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENUlbE_C1EOS2_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvEC1EOS4_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvEC1EOS4_,_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvEC2EOS4_
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_ESt8negationISt8is_finalIS3_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_
_ZN9QtPrivateL18makeCallableObjectIPFvvEZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS8_:
.LFB32117:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$0, -4(%rbp)
	movl	$88, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EOT_RNSt16remove_referenceIS3_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC1EOS3_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_createIS4_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_createIS4_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_createIS4_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE:
.LFB32118:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	movq	%rax, %rdx
	movl	$8, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	(%rax), %rax
	movq	%rax, (%rbx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data:
.LFB32119:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt9_Any_data9_M_accessIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERKT_v
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt11__addressofIKZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EPT_RS5_
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt10__invoke_rIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES6_E4typeEOS7_DpOS8_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt10__invoke_rIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES6_E4typeEOS7_DpOS8_
_ZSt10__invoke_rIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES6_E4typeEOS7_DpOS8_:
.LFB32120:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE
	movq	%rax, %rdx
	movl	%ebx, %ecx
	call	_ZSt13__invoke_implIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEET_St14__invoke_otherOT0_DpOT1_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNSt9_Any_data9_M_accessIPZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessIPZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERT_v
_ZNSt9_Any_data9_M_accessIPZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERT_v:
.LFB32121:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS6_St18_Manager_operation;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS6_St18_Manager_operation
_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_managerERSt9_Any_dataRKS6_St18_Manager_operation:
.LFB32122:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movl	%r8d, 48(%rbp)
	movl	48(%rbp), %eax
	cmpl	$3, %eax
	je	.L1583
	cmpl	$3, %eax
	jg	.L1584
	cmpl	$2, %eax
	je	.L1585
	cmpl	$2, %eax
	jg	.L1584
	testl	%eax, %eax
	je	.L1586
	cmpl	$1, %eax
	je	.L1587
	jmp	.L1584
.L1586:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
	leaq	_ZTIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_(%rip), %rdx
	movq	%rdx, (%rax)
	jmp	.L1584
.L1587:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERT_v
	movq	%rbx, (%rax)
	jmp	.L1584
.L1585:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E15_M_init_functorIRKS4_EEvRSt9_Any_dataOT_
	jmp	.L1584
.L1583:
	movq	32(%rbp), %rax
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE
	nop
.L1584:
	movl	$0, %eax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_createIS3_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_createIS3_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_createIS3_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE:
.LFB32123:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	movq	%rax, %rdx
	movl	$16, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS3_E4typeE
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, (%rbx)
	movq	%rdx, 8(%rbx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E14_M_get_pointerERKSt9_Any_data;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E14_M_get_pointerERKSt9_Any_data
_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E14_M_get_pointerERKSt9_Any_data:
.LFB32124:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt9_Any_data9_M_accessIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERKT_v
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt11__addressofIKZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EPT_RS4_
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt10__invoke_rIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES5_E4typeEOS6_DpOS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt10__invoke_rIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES5_E4typeEOS6_DpOS7_
_ZSt10__invoke_rIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEENSt9enable_ifIX16is_invocable_r_vIT_T0_DpT1_EES5_E4typeEOS6_DpOS7_:
.LFB32125:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rdx
	movl	%ebx, %ecx
	call	_ZSt13__invoke_implIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEET_St14__invoke_otherOT0_DpOT1_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNSt9_Any_data9_M_accessIPZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessIPZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERT_v
_ZNSt9_Any_data9_M_accessIPZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERT_v:
.LFB32126:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_managerERSt9_Any_dataRKS5_St18_Manager_operation;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_managerERSt9_Any_dataRKS5_St18_Manager_operation
_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_managerERSt9_Any_dataRKS5_St18_Manager_operation:
.LFB32127:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movl	%r8d, 48(%rbp)
	movl	48(%rbp), %eax
	cmpl	$3, %eax
	je	.L1596
	cmpl	$3, %eax
	jg	.L1597
	cmpl	$2, %eax
	je	.L1598
	cmpl	$2, %eax
	jg	.L1597
	testl	%eax, %eax
	je	.L1599
	cmpl	$1, %eax
	je	.L1600
	jmp	.L1597
.L1599:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPKSt9type_infoEERT_v
	leaq	_ZTIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_(%rip), %rdx
	movq	%rdx, (%rax)
	jmp	.L1597
.L1600:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIPZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERT_v
	movq	%rbx, (%rax)
	jmp	.L1597
.L1598:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E14_M_get_pointerERKSt9_Any_data
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E15_M_init_functorIRKS3_EEvRSt9_Any_dataOT_
	jmp	.L1597
.L1596:
	movq	32(%rbp), %rax
	movl	%r9d, %edx
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE
	nop
.L1597:
	movl	$0, %eax
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZZ4mainENKUlvE1_clEvEUlvE_ESt8negationISt8is_finalIS2_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZ4mainENKUlvE1_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIPFvvEZZ4mainENKUlvE1_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_
_ZN9QtPrivateL18makeCallableObjectIPFvvEZZ4mainENKUlvE1_clEvEUlvE_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_:
.LFB32128:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$0, -4(%rbp)
	movl	$88, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZZ4mainENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS2_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvEC1EOS2_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt13conjunction_vIJSt8is_emptyIZ4mainEUlvE1_ESt8negationISt8is_finalIS1_EEEE:
	.space 1
	.text
	.def	_ZN9QtPrivateL18makeCallableObjectIM16AsyncInitializerFvvEZ4mainEUlvE1_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL18makeCallableObjectIM16AsyncInitializerFvvEZ4mainEUlvE1_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_
_ZN9QtPrivateL18makeCallableObjectIM16AsyncInitializerFvvEZ4mainEUlvE1_EENSt9enable_ifIXgecl22countMatchingArgumentsIT_T0_EELi0EEPNS_15QSlotObjectBaseEE4typeEOS7_:
.LFB32129:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	$0, -4(%rbp)
	movl	$56, %ecx
	call	_Znwy
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZ4mainEUlvE1_EOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvEC1EOS1_
	movq	%rbx, %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRP15QTypedArrayDataIcEEONSt16remove_referenceIT_E4typeEOS5_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRP15QTypedArrayDataIcEEONSt16remove_referenceIT_E4typeEOS5_
	.def	_ZSt4moveIRP15QTypedArrayDataIcEEONSt16remove_referenceIT_E4typeEOS5_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRP15QTypedArrayDataIcEEONSt16remove_referenceIT_E4typeEOS5_
_ZSt4moveIRP15QTypedArrayDataIcEEONSt16remove_referenceIT_E4typeEOS5_:
.LFB32196:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRPcEONSt16remove_referenceIT_E4typeEOS3_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRPcEONSt16remove_referenceIT_E4typeEOS3_
	.def	_ZSt4moveIRPcEONSt16remove_referenceIT_E4typeEOS3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRPcEONSt16remove_referenceIT_E4typeEOS3_
_ZSt4moveIRPcEONSt16remove_referenceIT_E4typeEOS3_:
.LFB32197:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_
	.def	_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_
_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_:
.LFB32198:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRPDsEONSt16remove_referenceIT_E4typeEOS3_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRPDsEONSt16remove_referenceIT_E4typeEOS3_
	.def	_ZSt4moveIRPDsEONSt16remove_referenceIT_E4typeEOS3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRPDsEONSt16remove_referenceIT_E4typeEOS3_
_ZSt4moveIRPDsEONSt16remove_referenceIT_E4typeEOS3_:
.LFB32199:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt8_DestroyIP7QStringEvT_S2_,"x"
	.linkonce discard
	.globl	_ZSt8_DestroyIP7QStringEvT_S2_
	.def	_ZSt8_DestroyIP7QStringEvT_S2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8_DestroyIP7QStringEvT_S2_
_ZSt8_DestroyIP7QStringEvT_S2_:
.LFB32203:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt12_Destroy_auxILb0EE9__destroyIP7QStringEEvT_S4_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt4pairIP15QTypedArrayDataI7QStringEPS1_EC1IS3_S4_Lb1EEEOT_OT0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt4pairIP15QTypedArrayDataI7QStringEPS1_EC1IS3_S4_Lb1EEEOT_OT0_
	.def	_ZNSt4pairIP15QTypedArrayDataI7QStringEPS1_EC1IS3_S4_Lb1EEEOT_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt4pairIP15QTypedArrayDataI7QStringEPS1_EC1IS3_S4_Lb1EEEOT_OT0_
_ZNSt4pairIP15QTypedArrayDataI7QStringEPS1_EC1IS3_S4_Lb1EEEOT_OT0_:
.LFB32259:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIP15QTypedArrayDataI7QStringEEOT_RNSt16remove_referenceIS4_E4typeE
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIP7QStringEOT_RNSt16remove_referenceIS2_E4typeE
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 8(%rax)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE11needsDetachEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE11needsDetachEv
	.def	_ZNK17QArrayDataPointerI7QStringE11needsDetachEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE11needsDetachEv
_ZNK17QArrayDataPointerI7QStringE11needsDetachEv:
.LFB32260:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1617
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN10QArrayData11needsDetachEv
	testb	%al, %al
	je	.L1618
.L1617:
	movl	$1, %eax
	jmp	.L1619
.L1618:
	movl	$0, %eax
.L1619:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE13detachAndGrowEN10QArrayData14GrowthPositionExPPKS0_PS1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE13detachAndGrowEN10QArrayData14GrowthPositionExPPKS0_PS1_
	.def	_ZN17QArrayDataPointerI7QStringE13detachAndGrowEN10QArrayData14GrowthPositionExPPKS0_PS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE13detachAndGrowEN10QArrayData14GrowthPositionExPPKS0_PS1_
_ZN17QArrayDataPointerI7QStringE13detachAndGrowEN10QArrayData14GrowthPositionExPPKS0_PS1_:
.LFB32261:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE11needsDetachEv
	movb	%al, -2(%rbp)
	movb	$0, -1(%rbp)
	movzbl	-2(%rbp), %eax
	xorl	$1, %eax
	testb	%al, %al
	je	.L1622
	cmpq	$0, 32(%rbp)
	je	.L1623
	cmpl	$1, 24(%rbp)
	jne	.L1624
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv
	cmpq	%rax, 32(%rbp)
	jle	.L1623
.L1624:
	cmpl	$0, 24(%rbp)
	jne	.L1625
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv
	cmpq	%rax, 32(%rbp)
	jg	.L1625
.L1623:
	movl	$1, %eax
	jmp	.L1626
.L1625:
	movl	$0, %eax
.L1626:
	testb	%al, %al
	jne	.L1629
	movq	40(%rbp), %r8
	movq	32(%rbp), %rcx
	movl	24(%rbp), %edx
	movq	16(%rbp), %rax
	movq	%r8, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE20tryReadjustFreeSpaceEN10QArrayData14GrowthPositionExPPKS0_
	movb	%al, -1(%rbp)
.L1622:
	movzbl	-1(%rbp), %eax
	xorl	$1, %eax
	testb	%al, %al
	je	.L1621
	movq	48(%rbp), %r8
	movq	32(%rbp), %rcx
	movl	24(%rbp), %edx
	movq	16(%rbp), %rax
	movq	%r8, %r9
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE17reallocateAndGrowEN10QArrayData14GrowthPositionExPS1_
	jmp	.L1621
.L1629:
	nop
.L1621:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterC1EP17QArrayDataPointerIS1_Exx,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterC1EP17QArrayDataPointerIS1_Exx
	.def	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterC1EP17QArrayDataPointerIS1_Exx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterC1EP17QArrayDataPointerIS1_Exx
_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterC1EP17QArrayDataPointerIS1_Exx:
.LFB32264:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, (%rax)
	movq	24(%rbp), %rax
	movq	8(%rax), %rcx
	movq	32(%rbp), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	leaq	(%rcx,%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	16(%rbp), %rax
	movq	8(%rax), %rcx
	movq	40(%rbp), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	leaq	(%rcx,%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 16(%rax)
	movq	16(%rbp), %rax
	movq	40(%rbp), %rdx
	movq	%rdx, 24(%rax)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	16(%rax), %rax
	subq	32(%rbp), %rax
	movq	%rax, %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 32(%rax)
	movq	16(%rbp), %rax
	movq	32(%rax), %rcx
	movq	16(%rbp), %rax
	movq	8(%rax), %rdx
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	memmove
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterD1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterD1Ev
	.def	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterD1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterD1Ev
_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterD1Ev:
.LFB32267:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rax), %rax
	movq	%rax, -8(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	16(%rax), %rcx
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	-8(%rbp), %rdx
	addq	%rcx, %rdx
	movq	%rdx, 16(%rax)
	nop
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter9insertOneEOS1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter9insertOneEOS1_
	.def	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter9insertOneEOS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter9insertOneEOS1_
_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter9insertOneEOS1_:
.LFB32268:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN7QStringC1EOS_
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	leaq	24(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter10verifyPostEv
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringE6detachEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringE6detachEv
	.def	_ZN5QListI7QStringE6detachEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringE6detachEv
_ZN5QListI7QStringE6detachEv:
.LFB32269:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE6detachEPS1_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN5QListI7QStringE8iteratorC1EPS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN5QListI7QStringE8iteratorC1EPS0_
	.def	_ZN5QListI7QStringE8iteratorC1EPS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN5QListI7QStringE8iteratorC1EPS0_
_ZN5QListI7QStringE8iteratorC1EPS0_:
.LFB32272:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, (%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE7tagMaskEv,"x"
	.linkonce discard
	.globl	_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE7tagMaskEv
	.def	_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE7tagMaskEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE7tagMaskEv
_ZN14QTaggedPointerItN9QtPrivate23QConstPreservingPointerIvtE3TagEE7tagMaskEv:
.LFB32359:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZlsI8QVariantENSt9enable_ifIX9is_same_vIT_S0_EE6QDebugE4typeERKS3_RKS2_,"x"
	.linkonce discard
	.globl	_ZlsI8QVariantENSt9enable_ifIX9is_same_vIT_S0_EE6QDebugE4typeERKS3_RKS2_
	.def	_ZlsI8QVariantENSt9enable_ifIX9is_same_vIT_S0_EE6QDebugE4typeERKS3_RKS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZlsI8QVariantENSt9enable_ifIX9is_same_vIT_S0_EE6QDebugE4typeERKS3_RKS2_
_ZlsI8QVariantENSt9enable_ifIX9is_same_vIT_S0_EE6QDebugE4typeERKS3_RKS2_:
.LFB32361:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	40(%rbp), %rdx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN6QDebugC1ERKS_
	movq	32(%rbp), %rax
	leaq	-8(%rbp), %rcx
	movq	48(%rbp), %rdx
	movq	%rcx, %r8
	movq	%rax, %rcx
	movq	__imp__ZNK8QVariant12qdebugHelperE6QDebug(%rip), %rax
.LEHB300:
	call	*%rax
.LEHE300:
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	jmp	.L1641
.L1640:
	movq	%rax, %rbx
	leaq	-8(%rbp), %rax
	movq	%rax, %rcx
	movq	__imp__ZN6QDebugD1Ev(%rip), %rax
	call	*%rax
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB301:
	call	_Unwind_Resume
.LEHE301:
.L1641:
	movq	32(%rbp), %rax
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32361:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32361-.LLSDACSB32361
.LLSDACSB32361:
	.uleb128 .LEHB300-.LFB32361
	.uleb128 .LEHE300-.LEHB300
	.uleb128 .L1640-.LFB32361
	.uleb128 0
	.uleb128 .LEHB301-.LFB32361
	.uleb128 .LEHE301-.LEHB301
	.uleb128 0
	.uleb128 0
.LLSDACSE32361:
	.section	.text$_ZlsI8QVariantENSt9enable_ifIX9is_same_vIT_S0_EE6QDebugE4typeERKS3_RKS2_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1IbSaIvEJbEEERPT_St20_Sp_alloc_shared_tagIT0_EDpOT1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1IbSaIvEJbEEERPT_St20_Sp_alloc_shared_tagIT0_EDpOT1_
	.def	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1IbSaIvEJbEEERPT_St20_Sp_alloc_shared_tagIT0_EDpOT1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1IbSaIvEJbEEERPT_St20_Sp_alloc_shared_tagIT0_EDpOT1_
_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1IbSaIvEJbEEERPT_St20_Sp_alloc_shared_tagIT0_EDpOT1_:
.LFB32407:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$96, %rsp
	.seh_stackalloc	96
	leaq	96(%rsp), %rbp
	.seh_setframe	%rbp, 96
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	48(%rbp), %rax
	movq	%rax, -24(%rbp)
	leaq	-33(%rbp), %rax
	movq	%rax, -32(%rbp)
	nop
	nop
	leaq	-64(%rbp), %rax
	leaq	-33(%rbp), %rdx
	movq	%rax, %rcx
.LEHB302:
	call	_ZSt18__allocate_guardedISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEESt15__allocated_ptrIT_ERS7_
.LEHE302:
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEE3getEv
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %r8
	movl	%esi, %edx
	movq	%rbx, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEC1IJbEEES0_DpOT_
	movq	%rbx, -16(%rbp)
	leaq	-64(%rbp), %rax
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEaSEDn
	movq	32(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, (%rax)
	movq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE6_M_ptrEv
	movq	40(%rbp), %rdx
	movq	%rax, (%rdx)
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEED1Ev
	leaq	-33(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEED2Ev
	nop
	jmp	.L1645
.L1644:
	movq	%rax, %rbx
	leaq	-33(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEED2Ev
	nop
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB303:
	call	_Unwind_Resume
	nop
.LEHE303:
.L1645:
	addq	$96, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32407:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32407-.LLSDACSB32407
.LLSDACSB32407:
	.uleb128 .LEHB302-.LFB32407
	.uleb128 .LEHE302-.LEHB302
	.uleb128 .L1644-.LFB32407
	.uleb128 0
	.uleb128 .LEHB303-.LFB32407
	.uleb128 .LEHE303-.LEHB303
	.uleb128 0
	.uleb128 0
.LLSDACSE32407:
	.section	.text$_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1IbSaIvEJbEEERPT_St20_Sp_alloc_shared_tagIT0_EDpOT1_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE31_M_enable_shared_from_this_withIbbEENSt9enable_ifIXntsrNS2_15__has_esft_baseIT0_vEE5valueEvE4typeEPT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE31_M_enable_shared_from_this_withIbbEENSt9enable_ifIXntsrNS2_15__has_esft_baseIT0_vEE5valueEvE4typeEPT_
	.def	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE31_M_enable_shared_from_this_withIbbEENSt9enable_ifIXntsrNS2_15__has_esft_baseIT0_vEE5valueEvE4typeEPT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE31_M_enable_shared_from_this_withIbbEENSt9enable_ifIXntsrNS2_15__has_esft_baseIT0_vEE5valueEvE4typeEPT_
_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EE31_M_enable_shared_from_this_withIbbEENSt9enable_ifIXntsrNS2_15__has_esft_baseIT0_vEE5valueEvE4typeEPT_:
.LFB32408:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvED2Ev:
.LFB32411:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_vED2Ev
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvED2Ev
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32409:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1649
	cmpl	$1, 16(%rbp)
	je	.L1650
	jmp	.L1654
.L1649:
	cmpq	$0, -8(%rbp)
	je	.L1653
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_NS_4ListIJbEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$96, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1653
.L1650:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_JbEE4callINS_4ListIJbEEEvEEvRS9_PvPSF_
	jmp	.L1651
.L1653:
	nop
.L1651:
.L1654:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EONSt16remove_referenceIT_E4typeEOSB_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EONSt16remove_referenceIT_E4typeEOSB_
_ZSt4moveIRZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_EONSt16remove_referenceIT_E4typeEOSB_:
.LFB32413:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt10shared_ptrIbEC1EOS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt10shared_ptrIbEC1EOS0_
	.def	_ZNSt10shared_ptrIbEC1EOS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt10shared_ptrIbEC1EOS0_
_ZNSt10shared_ptrIbEC1EOS0_:
.LFB32416:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRSt10shared_ptrIbEEONSt16remove_referenceIT_E4typeEOS4_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2EOS2_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_C2EOS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_C2EOS7_
_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_C2EOS7_:
.LFB32419:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, (%rax)
	movq	40(%rbp), %rax
	movq	8(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	40(%rbp), %rdx
	addq	$16, %rdx
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbEC1EOS0_
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	40(%rbp), %rdx
	addq	$32, %rdx
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbEC1EOS0_
	movq	32(%rbp), %rax
	addq	$48, %rax
	movq	40(%rbp), %rdx
	addq	$48, %rdx
	movq	%rax, %rcx
.LEHB304:
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE_C1EOS7_
.LEHE304:
	jmp	.L1661
.L1660:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	addq	$32, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt10shared_ptrIbED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB305:
	call	_Unwind_Resume
	nop
.LEHE305:
.L1661:
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32419:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32419-.LLSDACSB32419
.LLSDACSB32419:
	.uleb128 .LEHB304-.LFB32419
	.uleb128 .LEHE304-.LEHB304
	.uleb128 .L1660-.LFB32419
	.uleb128 0
	.uleb128 .LEHB305-.LFB32419
	.uleb128 .LEHE305-.LEHB305
	.uleb128 0
	.uleb128 0
.LLSDACSE32419:
	.text
	.seh_endproc
	.def	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_C1EOS7_;	.scl	3;	.type	32;	.endef
	.set	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_C1EOS7_,_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_C2EOS7_
	.align 2
	.def	_ZN9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_vED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_vED2Ev
_ZN9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_vED2Ev:
.LFB32422:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvEC2EOS9_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvEC2EOS9_
_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvEC2EOS9_:
.LFB32424:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	32(%rbp), %rax
	leaq	16(%rax), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EONSt16remove_referenceIT_E4typeEOSB_
	movq	%rax, %rdx
	movq	%rbx, %rcx
.LEHB306:
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENUlvE1_C1EOS7_
.LEHE306:
	jmp	.L1666
.L1665:
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB307:
	call	_Unwind_Resume
	nop
.LEHE307:
.L1666:
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32424:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32424-.LLSDACSB32424
.LLSDACSB32424:
	.uleb128 .LEHB306-.LFB32424
	.uleb128 .LEHE306-.LEHB306
	.uleb128 .L1665-.LFB32424
	.uleb128 0
	.uleb128 .LEHB307-.LFB32424
	.uleb128 .LEHE307-.LEHB307
	.uleb128 0
	.uleb128 0
.LLSDACSE32424:
	.text
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvEC1EOS9_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvEC1EOS9_,_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvEC2EOS9_
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvEC2EOS4_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvEC2EOS4_
_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvEC2EOS4_:
.LFB32427:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EONSt16remove_referenceIT_E4typeEOS6_
	movq	16(%rbp), %rdx
	movq	(%rax), %rax
	movq	%rax, 16(%rdx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvEC1EOS4_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvEC1EOS4_,_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvEC2EOS4_
	.section	.text$_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJS1_EEEvxDpOT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJS1_EEEvxDpOT_
	.def	_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJS1_EEEvxDpOT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJS1_EEEvxDpOT_
_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJS1_EEEvxDpOT_:
.LFB32429:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$136, %rsp
	.seh_stackalloc	136
	leaq	128(%rsp), %rbp
	.seh_setframe	%rbp, 128
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE11needsDetachEv
	movb	%al, -1(%rbp)
	movzbl	-1(%rbp), %eax
	xorl	$1, %eax
	testb	%al, %al
	je	.L1669
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	cmpq	%rax, 40(%rbp)
	jne	.L1670
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv
	testq	%rax, %rax
	je	.L1670
	movl	$1, %eax
	jmp	.L1671
.L1670:
	movl	$0, %eax
.L1671:
	testb	%al, %al
	je	.L1672
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE3endEv
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN7QStringC1EOS_
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	leaq	1(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 16(%rax)
	jmp	.L1668
.L1672:
	cmpq	$0, 40(%rbp)
	jne	.L1674
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv
	testq	%rax, %rax
	je	.L1674
	movl	$1, %eax
	jmp	.L1675
.L1674:
	movl	$0, %eax
.L1675:
	testb	%al, %al
	je	.L1669
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	subq	$24, %rax
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN7QStringC1EOS_
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	leaq	-24(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	leaq	1(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 16(%rax)
	jmp	.L1668
.L1669:
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardI7QStringEOT_RNSt16remove_referenceIS1_E4typeE
	movq	%rax, %rdx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EOS_
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	testq	%rax, %rax
	je	.L1676
	cmpq	$0, 40(%rbp)
	jne	.L1676
	movl	$1, %eax
	jmp	.L1677
.L1676:
	movl	$0, %eax
.L1677:
	movb	%al, -2(%rbp)
	cmpb	$0, -2(%rbp)
	je	.L1678
	movl	$1, %eax
	jmp	.L1679
.L1678:
	movl	$0, %eax
.L1679:
	movl	%eax, -8(%rbp)
	movq	32(%rbp), %rax
	movl	-8(%rbp), %edx
	movq	$0, 32(%rsp)
	movl	$0, %r9d
	movl	$1, %r8d
	movq	%rax, %rcx
.LEHB308:
	call	_ZN17QArrayDataPointerI7QStringE13detachAndGrowEN10QArrayData14GrowthPositionExPPKS0_PS1_
.LEHE308:
	cmpb	$0, -2(%rbp)
	je	.L1680
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	subq	$24, %rax
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN7QStringC1EOS_
	movq	32(%rbp), %rax
	movq	8(%rax), %rax
	leaq	-24(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	leaq	1(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 16(%rax)
	jmp	.L1681
.L1680:
	movq	32(%rbp), %rdx
	movq	40(%rbp), %rcx
	leaq	-48(%rbp), %rax
	movl	$1, %r9d
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterC1EP17QArrayDataPointerIS1_Exx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter9insertOneEOS1_
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8InserterD1Ev
.L1681:
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	jmp	.L1668
.L1684:
	movq	%rax, %rbx
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB309:
	call	_Unwind_Resume
	nop
.LEHE309:
.L1668:
	addq	$136, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32429:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32429-.LLSDACSB32429
.LLSDACSB32429:
	.uleb128 .LEHB308-.LFB32429
	.uleb128 .LEHE308-.LEHB308
	.uleb128 .L1684-.LFB32429
	.uleb128 0
	.uleb128 .LEHB309-.LFB32429
	.uleb128 .LEHE309-.LEHB309
	.uleb128 0
	.uleb128 0
.LLSDACSE32429:
	.section	.text$_ZN9QtPrivate16QMovableArrayOpsI7QStringE7emplaceIJS1_EEEvxDpOT_,"x"
	.linkonce discard
	.seh_endproc
	.text
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvEC2EOS1_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvEC2EOS1_
_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvEC2EOS1_:
.LFB32431:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZ4mainEUlvE_EONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate6detail33StorageEmptyBaseClassOptimizationIZ4mainEUlvE_vEC2EOS2_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvEC1EOS1_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvEC1EOS1_,_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvEC2EOS1_
	.section	.text$_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvED1Ev
	.def	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvED1Ev
_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvED1Ev:
.LFB32436:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEPS1_PPvPb,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEPS1_PPvPb
	.def	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEPS1_PPvPb;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEPS1_PPvPb
_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEPS1_PPvPb:
.LFB32433:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movl	%ecx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$2, 32(%rbp)
	je	.L1688
	cmpl	$2, 32(%rbp)
	jg	.L1696
	cmpl	$0, 32(%rbp)
	je	.L1690
	cmpl	$1, 32(%rbp)
	je	.L1691
	jmp	.L1696
.L1690:
	cmpq	$0, -8(%rbp)
	je	.L1697
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIM7QObjectFvvENS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$32, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1697
.L1691:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIM7QObjectFvvEvE6objectEv
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	56(%rbp), %rcx
	movq	48(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctionPointerIM7QObjectFvvEE4callINS_4ListIJEEEvEEvS3_PS1_PPv
	jmp	.L1689
.L1688:
	movq	56(%rbp), %rax
	movq	(%rax), %rbx
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIM7QObjectFvvEvE6objectEv
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, %rcx
	cmpq	%rcx, %rbx
	jne	.L1693
	movq	56(%rbp), %rcx
	movq	8(%rcx), %rcx
	movq	%rdx, %rax
	cmpq	%rax, %rcx
	je	.L1694
	movq	56(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	jne	.L1693
.L1694:
	movl	$1, %edx
	jmp	.L1695
.L1693:
	movl	$0, %edx
.L1695:
	movq	64(%rbp), %rax
	movb	%dl, (%rax)
	jmp	.L1689
.L1697:
	nop
.L1689:
.L1696:
	nop
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRM7QObjectFvvEEONSt16remove_referenceIT_E4typeEOS5_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRM7QObjectFvvEEONSt16remove_referenceIT_E4typeEOS5_
	.def	_ZSt4moveIRM7QObjectFvvEEONSt16remove_referenceIT_E4typeEOS5_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRM7QObjectFvvEEONSt16remove_referenceIT_E4typeEOS5_
_ZSt4moveIRM7QObjectFvvEEONSt16remove_referenceIT_E4typeEOS5_:
.LFB32437:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvEC2EOS2_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvEC2EOS2_
_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvEC2EOS2_:
.LFB32439:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZZ4mainENKUlvE0_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS4_
	movq	16(%rbp), %rcx
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, 16(%rcx)
	movq	%rdx, 24(%rcx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvEC1EOS2_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvEC1EOS2_,_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvEC2EOS2_
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvEC2EOS1_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvEC2EOS1_
_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvEC2EOS1_:
.LFB32442:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZ4mainEUlvE0_EONSt16remove_referenceIT_E4typeEOS3_
	movq	16(%rbp), %rcx
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, 16(%rcx)
	movq	%rdx, 24(%rcx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvEC1EOS1_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvEC1EOS1_,_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvEC2EOS1_
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_C2EOS2_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_C2EOS2_
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_C2EOS2_:
.LFB32446:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	24(%rbp), %rdx
	addq	$8, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_C1EOS2_;	.scl	3;	.type	32;	.endef
	.set	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_C1EOS2_,_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_C2EOS2_
	.align 2
	.def	_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_vED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_vED2Ev
_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_vED2Ev:
.LFB32449:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvEC2EOS4_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvEC2EOS4_
_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvEC2EOS4_:
.LFB32451:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	32(%rbp), %rax
	leaq	16(%rax), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS6_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE_C1EOS2_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvEC1EOS4_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvEC1EOS4_,_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvEC2EOS4_
	.align 2
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_C2EOS2_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_C2EOS2_
_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_C2EOS2_:
.LFB32455:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	24(%rbp), %rdx
	addq	$8, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_C1EOS2_;	.scl	3;	.type	32;	.endef
	.set	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_C1EOS2_,_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_C2EOS2_
	.align 2
	.def	_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_vED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_vED2Ev
_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_vED2Ev:
.LFB32458:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC2EOS4_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC2EOS4_
_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC2EOS4_:
.LFB32460:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	32(%rbp), %rax
	leaq	16(%rax), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EONSt16remove_referenceIT_E4typeEOS6_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENUlvE0_C1EOS2_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC1EOS4_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC1EOS4_,_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC2EOS4_
	.align 2
	.def	_ZNKSt9_Any_data9_M_accessIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERKT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNKSt9_Any_data9_M_accessIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERKT_v
_ZNKSt9_Any_data9_M_accessIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERKT_v:
.LFB32462:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt11__addressofIKZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EPT_RS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt11__addressofIKZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EPT_RS7_
_ZSt11__addressofIKZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EPT_RS7_:
.LFB32463:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE
_ZSt7forwardIRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE:
.LFB32464:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt13__invoke_implIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEET_St14__invoke_otherOT0_DpOT1_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt13__invoke_implIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEET_St14__invoke_otherOT0_DpOT1_
_ZSt13__invoke_implIvRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_JEET_St14__invoke_otherOT0_DpOT1_:
.LFB32465:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rdx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE
	movq	%rax, %rcx
	call	_ZZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E15_M_init_functorIRKS6_EEvRSt9_Any_dataOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E15_M_init_functorIRKS6_EEvRSt9_Any_dataOT_
_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E15_M_init_functorIRKS6_EEvRSt9_Any_dataOT_:
.LFB32466:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRKZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS8_E4typeE
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movl	%ebx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_createIRKS6_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE:
.LFB32467:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERT_v
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNKSt9_Any_data9_M_accessIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERKT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNKSt9_Any_data9_M_accessIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERKT_v
_ZNKSt9_Any_data9_M_accessIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERKT_v:
.LFB32468:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt11__addressofIKZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EPT_RS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt11__addressofIKZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EPT_RS6_
_ZSt11__addressofIKZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EPT_RS6_:
.LFB32469:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
_ZSt7forwardIRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE:
.LFB32470:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt13__invoke_implIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEET_St14__invoke_otherOT0_DpOT1_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt13__invoke_implIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEET_St14__invoke_otherOT0_DpOT1_
_ZSt13__invoke_implIvRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_JEET_St14__invoke_otherOT0_DpOT1_:
.LFB32471:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rdx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
	movq	%rax, %rcx
	call	_ZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E15_M_init_functorIRKS5_EEvRSt9_Any_dataOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E15_M_init_functorIRKS5_EEvRSt9_Any_dataOT_
_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E15_M_init_functorIRKS5_EEvRSt9_Any_dataOT_:
.LFB32472:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRKZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movl	%ebx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_createIRKS5_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE:
.LFB32473:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERT_v
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvED2Ev:
.LFB32476:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_vED2Ev
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvED2Ev
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32474:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1730
	cmpl	$1, 16(%rbp)
	je	.L1731
	jmp	.L1735
.L1730:
	cmpq	$0, -8(%rbp)
	je	.L1734
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_NS_4ListIJbEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$88, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1734
.L1731:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_JbEE4callINS_4ListIJbEEEvEEvRS4_PvPSA_
	jmp	.L1732
.L1734:
	nop
.L1732:
.L1735:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EONSt16remove_referenceIT_E4typeEOS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EONSt16remove_referenceIT_E4typeEOS6_
_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_EONSt16remove_referenceIT_E4typeEOS6_:
.LFB32478:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_C2EOS1_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_C2EOS1_
_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_C2EOS1_:
.LFB32481:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	24(%rbp), %rdx
	addq	$8, %rdx
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE_C1ERKS1_
	movq	16(%rbp), %rax
	leaq	64(%rax), %rdx
	movq	24(%rbp), %rax
	movq	64(%rax), %rax
	movq	%rax, (%rdx)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_C1EOS1_;	.scl	3;	.type	32;	.endef
	.set	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_C1EOS1_,_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_C2EOS1_
	.align 2
	.def	_ZN9QtPrivate6detail14StorageByValueIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_vED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate6detail14StorageByValueIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_vED2Ev
_ZN9QtPrivate6detail14StorageByValueIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_vED2Ev:
.LFB32484:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC2EOS3_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC2EOS3_
_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC2EOS3_:
.LFB32486:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	32(%rbp), %rax
	leaq	16(%rax), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EONSt16remove_referenceIT_E4typeEOS5_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENUlvE0_C1EOS1_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC1EOS3_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC1EOS3_,_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvEC2EOS3_
	.align 2
	.def	_ZNKSt9_Any_data9_M_accessIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERKT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNKSt9_Any_data9_M_accessIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERKT_v
_ZNKSt9_Any_data9_M_accessIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERKT_v:
.LFB32488:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt11__addressofIKZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EPT_RS5_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt11__addressofIKZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EPT_RS5_
_ZSt11__addressofIKZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EPT_RS5_:
.LFB32489:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE
_ZSt7forwardIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE:
.LFB32490:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt13__invoke_implIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEET_St14__invoke_otherOT0_DpOT1_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt13__invoke_implIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEET_St14__invoke_otherOT0_DpOT1_
_ZSt13__invoke_implIvRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_JEET_St14__invoke_otherOT0_DpOT1_:
.LFB32491:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rdx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS5_E4typeE
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E15_M_init_functorIRKS4_EEvRSt9_Any_dataOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E15_M_init_functorIRKS4_EEvRSt9_Any_dataOT_
_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E15_M_init_functorIRKS4_EEvRSt9_Any_dataOT_:
.LFB32492:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRKZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movl	%ebx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_createIRKS4_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE:
.LFB32493:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERT_v
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNKSt9_Any_data9_M_accessIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERKT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNKSt9_Any_data9_M_accessIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERKT_v
_ZNKSt9_Any_data9_M_accessIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERKT_v:
.LFB32494:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNKSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt11__addressofIKZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EPT_RS4_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt11__addressofIKZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EPT_RS4_
_ZSt11__addressofIKZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EPT_RS4_:
.LFB32495:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS4_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS4_E4typeE
_ZSt7forwardIRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS4_E4typeE:
.LFB32496:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt13__invoke_implIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEET_St14__invoke_otherOT0_DpOT1_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt13__invoke_implIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEET_St14__invoke_otherOT0_DpOT1_
_ZSt13__invoke_implIvRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_JEET_St14__invoke_otherOT0_DpOT1_:
.LFB32497:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rdx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS4_E4typeE
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E15_M_init_functorIRKS3_EEvRSt9_Any_dataOT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E15_M_init_functorIRKS3_EEvRSt9_Any_dataOT_
_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E15_M_init_functorIRKS3_EEvRSt9_Any_dataOT_:
.LFB32498:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRKZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS5_E4typeE
	movq	%rax, %rdx
	movq	32(%rbp), %rax
	movl	%ebx, %r8d
	movq	%rax, %rcx
	call	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_createIRKS3_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E10_M_destroyERSt9_Any_dataSt17integral_constantIbLb1EE:
.LFB32499:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERT_v
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZZ4mainENKUlvE1_clEvENUlvE_C2EOS0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZZ4mainENKUlvE1_clEvENUlvE_C2EOS0_
_ZZZ4mainENKUlvE1_clEvENUlvE_C2EOS0_:
.LFB32502:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	24(%rbp), %rax
	movq	8(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	24(%rbp), %rax
	movzbl	16(%rax), %edx
	movq	16(%rbp), %rax
	movb	%dl, 16(%rax)
	movq	16(%rbp), %rax
	addq	$24, %rax
	movq	24(%rbp), %rdx
	addq	$24, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	movq	16(%rbp), %rax
	addq	$48, %rax
	movq	24(%rbp), %rdx
	addq	$48, %rdx
	movq	%rax, %rcx
	call	_ZN7QStringC1ERKS_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZZZ4mainENKUlvE1_clEvENUlvE_C1EOS0_;	.scl	3;	.type	32;	.endef
	.set	_ZZZ4mainENKUlvE1_clEvENUlvE_C1EOS0_,_ZZZ4mainENKUlvE1_clEvENUlvE_C2EOS0_
	.align 2
	.def	_ZN9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE1_clEvEUlvE_vED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE1_clEvEUlvE_vED2Ev
_ZN9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE1_clEvEUlvE_vED2Ev:
.LFB32505:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZZZ4mainENKUlvE1_clEvENUlvE_D1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvEC2EOS2_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvEC2EOS2_
_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvEC2EOS2_:
.LFB32507:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	32(%rbp), %rax
	leaq	16(%rax), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZZ4mainENKUlvE1_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS4_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZZZ4mainENKUlvE1_clEvENUlvE_C1EOS0_
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvEC1EOS2_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvEC1EOS2_,_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvEC2EOS2_
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvEC2EOS1_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvEC2EOS1_
_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvEC2EOS1_:
.LFB32510:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	leaq	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb(%rip), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseC2EPFviPS0_P7QObjectPPvPbE
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZ4mainEUlvE1_EONSt16remove_referenceIT_E4typeEOS3_
	movq	32(%rbp), %rdx
	movq	(%rax), %rcx
	movq	8(%rax), %rbx
	movq	%rcx, 16(%rdx)
	movq	%rbx, 24(%rdx)
	movq	16(%rax), %rcx
	movq	24(%rax), %rbx
	movq	%rcx, 32(%rdx)
	movq	%rbx, 40(%rdx)
	movq	32(%rax), %rax
	movq	%rax, 48(%rdx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvEC1EOS1_;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvEC1EOS1_,_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvEC2EOS1_
	.section	.text$_ZNSt12_Destroy_auxILb0EE9__destroyIP7QStringEEvT_S4_,"x"
	.linkonce discard
	.globl	_ZNSt12_Destroy_auxILb0EE9__destroyIP7QStringEEvT_S4_
	.def	_ZNSt12_Destroy_auxILb0EE9__destroyIP7QStringEEvT_S4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt12_Destroy_auxILb0EE9__destroyIP7QStringEEvT_S4_
_ZNSt12_Destroy_auxILb0EE9__destroyIP7QStringEEvT_S4_:
.LFB32545:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	jmp	.L1766
.L1767:
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt11__addressofI7QStringEPT_RS1_
	movq	%rax, %rcx
	call	_ZSt8_DestroyI7QStringEvPT_
	addq	$24, 16(%rbp)
.L1766:
	movq	16(%rbp), %rax
	cmpq	24(%rbp), %rax
	jne	.L1767
	nop
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt7forwardIP15QTypedArrayDataI7QStringEEOT_RNSt16remove_referenceIS4_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIP15QTypedArrayDataI7QStringEEOT_RNSt16remove_referenceIS4_E4typeE
	.def	_ZSt7forwardIP15QTypedArrayDataI7QStringEEOT_RNSt16remove_referenceIS4_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIP15QTypedArrayDataI7QStringEEOT_RNSt16remove_referenceIS4_E4typeE
_ZSt7forwardIP15QTypedArrayDataI7QStringEEOT_RNSt16remove_referenceIS4_E4typeE:
.LFB32561:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt7forwardIP7QStringEOT_RNSt16remove_referenceIS2_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIP7QStringEOT_RNSt16remove_referenceIS2_E4typeE
	.def	_ZSt7forwardIP7QStringEOT_RNSt16remove_referenceIS2_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIP7QStringEOT_RNSt16remove_referenceIS2_E4typeE
_ZSt7forwardIP7QStringEOT_RNSt16remove_referenceIS2_E4typeE:
.LFB32562:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE20tryReadjustFreeSpaceEN10QArrayData14GrowthPositionExPPKS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE20tryReadjustFreeSpaceEN10QArrayData14GrowthPositionExPPKS0_
	.def	_ZN17QArrayDataPointerI7QStringE20tryReadjustFreeSpaceEN10QArrayData14GrowthPositionExPPKS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE20tryReadjustFreeSpaceEN10QArrayData14GrowthPositionExPPKS0_
_ZN17QArrayDataPointerI7QStringE20tryReadjustFreeSpaceEN10QArrayData14GrowthPositionExPPKS0_:
.LFB32563:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$80, %rsp
	.seh_stackalloc	80
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	%edx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE22constAllocatedCapacityEv
	movq	%rax, -16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv
	movq	%rax, -24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv
	movq	%rax, -32(%rbp)
	movq	$0, -8(%rbp)
	cmpl	$0, 24(%rbp)
	jne	.L1773
	movq	-24(%rbp), %rax
	cmpq	32(%rbp), %rax
	jl	.L1773
	movq	16(%rbp), %rax
	movq	16(%rax), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rax, %rdx
	movq	-16(%rbp), %rax
	addq	%rax, %rax
	cmpq	%rax, %rdx
	jl	.L1774
.L1773:
	cmpl	$1, 24(%rbp)
	jne	.L1775
	movq	-32(%rbp), %rax
	cmpq	32(%rbp), %rax
	jl	.L1775
	movq	16(%rbp), %rax
	movq	16(%rax), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	cmpq	%rax, -16(%rbp)
	jle	.L1775
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	movq	-16(%rbp), %rdx
	subq	%rax, %rdx
	movq	%rdx, %rax
	subq	32(%rbp), %rax
	movq	%rax, %rdx
	shrq	$63, %rdx
	addq	%rdx, %rax
	sarq	%rax
	movq	%rax, -48(%rbp)
	movl	$0, -36(%rbp)
	leaq	-48(%rbp), %rdx
	leaq	-36(%rbp), %rax
	movq	%rax, %rcx
	call	_Z4qMaxIixEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_
	movq	32(%rbp), %rdx
	addq	%rdx, %rax
	movq	%rax, -8(%rbp)
	jmp	.L1774
.L1775:
	movl	$0, %eax
	jmp	.L1776
.L1774:
	movq	-8(%rbp), %rax
	subq	-24(%rbp), %rax
	movq	%rax, %rdx
	movq	40(%rbp), %rcx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE8relocateExPPKS0_
	movl	$1, %eax
.L1776:
	addq	$80, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE17reallocateAndGrowEN10QArrayData14GrowthPositionExPS1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE17reallocateAndGrowEN10QArrayData14GrowthPositionExPS1_
	.def	_ZN17QArrayDataPointerI7QStringE17reallocateAndGrowEN10QArrayData14GrowthPositionExPS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE17reallocateAndGrowEN10QArrayData14GrowthPositionExPS1_
_ZN17QArrayDataPointerI7QStringE17reallocateAndGrowEN10QArrayData14GrowthPositionExPS1_:
.LFB32564:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$64, %rsp
	.seh_stackalloc	64
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movl	%edx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	%r9, 56(%rbp)
	cmpl	$0, 40(%rbp)
	jne	.L1778
	cmpq	$0, 56(%rbp)
	jne	.L1778
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE11needsDetachEv
	xorl	$1, %eax
	testb	%al, %al
	je	.L1778
	cmpq	$0, 48(%rbp)
	jle	.L1778
	movl	$1, %eax
	jmp	.L1779
.L1778:
	movl	$0, %eax
.L1779:
	testb	%al, %al
	je	.L1780
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEptEv
	movq	%rax, %rsi
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE22constAllocatedCapacityEv
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv
	subq	%rax, %rbx
	movq	%rbx, %rdx
	movq	48(%rbp), %rax
	addq	%rdx, %rax
	movl	$0, %r8d
	movq	%rax, %rdx
	movq	%rsi, %rcx
.LEHB310:
	call	_ZN9QtPrivate16QMovableArrayOpsI7QStringE10reallocateExN10QArrayData16AllocationOptionE
	jmp	.L1777
.L1780:
	leaq	-32(%rbp), %rax
	movl	40(%rbp), %r8d
	movq	48(%rbp), %rcx
	movq	32(%rbp), %rdx
	movl	%r8d, %r9d
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE12allocateGrowERKS1_xN10QArrayData14GrowthPositionE
.LEHE310:
	cmpq	$0, 48(%rbp)
	jle	.L1782
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE4dataEv
	testq	%rax, %rax
	sete	%al
	testb	%al, %al
	je	.L1782
	movq	__imp__Z9qBadAllocv(%rip), %rax
.LEHB311:
	call	*%rax
.LEHE311:
.L1782:
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	testq	%rax, %rax
	je	.L1783
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	movq	%rax, -8(%rbp)
	cmpq	$0, 48(%rbp)
	jns	.L1784
	movq	48(%rbp), %rax
	addq	%rax, -8(%rbp)
.L1784:
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE11needsDetachEv
	testb	%al, %al
	jne	.L1785
	cmpq	$0, 56(%rbp)
	je	.L1786
.L1785:
	movl	$1, %eax
	jmp	.L1787
.L1786:
	movl	$0, %eax
.L1787:
	testb	%al, %al
	je	.L1788
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEptEv
	movq	%rax, %rsi
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	movq	%rax, %rcx
	movq	-8(%rbp), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	leaq	(%rcx,%rax), %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	movq	%rbx, %r8
	movq	%rax, %rdx
	movq	%rsi, %rcx
	call	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10copyAppendEPKS1_S4_
	jmp	.L1783
.L1788:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEptEv
	movq	%rax, %rsi
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	movq	%rax, %rcx
	movq	-8(%rbp), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	leaq	(%rcx,%rax), %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	movq	%rbx, %r8
	movq	%rax, %rdx
	movq	%rsi, %rcx
	call	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10moveAppendEPS1_S3_
.L1783:
	leaq	-32(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE4swapERS1_
	cmpq	$0, 56(%rbp)
	je	.L1789
	leaq	-32(%rbp), %rdx
	movq	56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE4swapERS1_
.L1789:
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringED1Ev
	jmp	.L1777
.L1791:
	movq	%rax, %rbx
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringED1Ev
	movq	%rbx, %rax
	movq	%rax, %rcx
.LEHB312:
	call	_Unwind_Resume
	nop
.LEHE312:
.L1777:
	addq	$64, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rbp
	ret
	.seh_handler	__gxx_personality_seh0, @unwind, @except
	.seh_handlerdata
.LLSDA32564:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE32564-.LLSDACSB32564
.LLSDACSB32564:
	.uleb128 .LEHB310-.LFB32564
	.uleb128 .LEHE310-.LEHB310
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB311-.LFB32564
	.uleb128 .LEHE311-.LEHB311
	.uleb128 .L1791-.LFB32564
	.uleb128 0
	.uleb128 .LEHB312-.LFB32564
	.uleb128 .LEHE312-.LEHB312
	.uleb128 0
	.uleb128 0
.LLSDACSE32564:
	.section	.text$_ZN17QArrayDataPointerI7QStringE17reallocateAndGrowEN10QArrayData14GrowthPositionExPS1_,"x"
	.linkonce discard
	.seh_endproc
	.section	.text$_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter10verifyPostEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter10verifyPostEv
	.def	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter10verifyPostEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter10verifyPostEv
_ZN9QtPrivate16QMovableArrayOpsI7QStringE8Inserter10verifyPostEv:
.LFB32565:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE6detachEPS1_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE6detachEPS1_
	.def	_ZN17QArrayDataPointerI7QStringE6detachEPS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE6detachEPS1_
_ZN17QArrayDataPointerI7QStringE6detachEPS1_:
.LFB32566:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE11needsDetachEv
	testb	%al, %al
	je	.L1795
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, %r9
	movl	$0, %r8d
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE17reallocateAndGrowEN10QArrayData14GrowthPositionExPS1_
.L1795:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt18__allocate_guardedISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEESt15__allocated_ptrIT_ERS7_,"x"
	.linkonce discard
	.globl	_ZSt18__allocate_guardedISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEESt15__allocated_ptrIT_ERS7_
	.def	_ZSt18__allocate_guardedISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEESt15__allocated_ptrIT_ERS7_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt18__allocate_guardedISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEESt15__allocated_ptrIT_ERS7_
_ZSt18__allocate_guardedISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEESt15__allocated_ptrIT_ERS7_:
.LFB32685:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	$1, -16(%rbp)
	movq	-16(%rbp), %rdx
	movq	-8(%rbp), %rax
	movl	$0, %r8d
	movq	%rax, %rcx
	call	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE8allocateEyPKv
	movq	%rax, %rcx
	nop
	movq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEC1ERS5_PS4_
	movq	16(%rbp), %rax
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEED1Ev
	.def	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEED1Ev
_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEED1Ev:
.LFB32688:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	testq	%rax, %rax
	je	.L1801
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	movq	16(%rbp), %rdx
	movq	(%rdx), %rdx
	movq	%rdx, -8(%rbp)
	movq	%rax, -16(%rbp)
	movq	$1, -24(%rbp)
	movq	-24(%rbp), %rcx
	movq	-16(%rbp), %rdx
	movq	-8(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE10deallocateEPS4_y
	nop
.L1801:
	nop
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEE3getEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEE3getEv
	.def	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEE3getEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEE3getEv
_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEE3getEv:
.LFB32689:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	movq	%rax, %rcx
	call	_ZSt12__to_addressISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEPT_S6_
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEC1IJbEEES0_DpOT_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEC1IJbEEES0_DpOT_
	.def	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEC1IJbEEES0_DpOT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEC1IJbEEES0_DpOT_
_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEC1IJbEEES0_DpOT_:
.LFB32692:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%r8, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EEC2Ev
	leaq	16+_ZTVSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE(%rip), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, (%rax)
	movq	32(%rbp), %rax
	addq	$16, %rax
	movl	%ebx, %edx
	movq	%rax, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_ImplC1ES0_
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE6_M_ptrEv
	movq	%rax, -8(%rbp)
	movq	%rbx, -16(%rbp)
	movq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE
	movq	%rax, %rdx
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt10_ConstructIbJbEEvPT_DpOT0_
	nop
	nop
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEaSEDn,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEaSEDn
	.def	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEaSEDn;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEaSEDn
_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEaSEDn:
.LFB32693:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	$0, 8(%rax)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE6_M_ptrEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE6_M_ptrEv
	.def	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE6_M_ptrEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE6_M_ptrEv
_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE6_M_ptrEv:
.LFB32694:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZN9__gnu_cxx16__aligned_bufferIbE6_M_ptrEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_vE6objectEv:
.LFB32695:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_JbEE4callINS_4ListIJbEEEvEEvRS9_PvPSF_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_JbEE4callINS_4ListIJbEEEvEEvRS9_PvPSF_
_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_JbEE4callINS_4ListIJbEEEvEEvRS9_PvPSF_:
.LFB32696:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSD_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRSt10shared_ptrIbEEONSt16remove_referenceIT_E4typeEOS4_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRSt10shared_ptrIbEEONSt16remove_referenceIT_E4typeEOS4_
	.def	_ZSt4moveIRSt10shared_ptrIbEEONSt16remove_referenceIT_E4typeEOS4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRSt10shared_ptrIbEEONSt16remove_referenceIT_E4typeEOS4_
_ZSt4moveIRSt10shared_ptrIbEEONSt16remove_referenceIT_E4typeEOS4_:
.LFB32697:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2EOS2_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2EOS2_
	.def	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2EOS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2EOS2_
_ZNSt12__shared_ptrIbLN9__gnu_cxx12_Lock_policyE2EEC2EOS2_:
.LFB32699:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1Ev
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	24(%rbp), %rdx
	addq	$8, %rdx
	movq	%rax, %rcx
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EE7_M_swapERS2_
	movq	24(%rbp), %rax
	movq	$0, (%rax)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvED2Ev:
.LFB32703:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_vED2Ev
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvED2Ev
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E:
	.space 1
	.text
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32701:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1817
	cmpl	$1, 16(%rbp)
	je	.L1818
	jmp	.L1822
.L1817:
	cmpq	$0, -8(%rbp)
	je	.L1821
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$112, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1821
.L1818:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_JEE4callINS_4ListIJEEEvEEvRS9_PvPSF_
	jmp	.L1819
.L1821:
	nop
.L1819:
.L1822:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EONSt16remove_referenceIT_E4typeEOSB_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EONSt16remove_referenceIT_E4typeEOSB_
_ZSt4moveIRZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_EONSt16remove_referenceIT_E4typeEOSB_:
.LFB32706:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvED2Ev:
.LFB32709:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvED2Ev
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E:
	.space 1
	.text
	.def	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32707:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1827
	cmpl	$1, 16(%rbp)
	je	.L1828
	jmp	.L1832
.L1827:
	cmpq	$0, -8(%rbp)
	je	.L1831
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$24, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1831
.L1828:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_
	jmp	.L1829
.L1831:
	nop
.L1829:
.L1832:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EONSt16remove_referenceIT_E4typeEOS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EONSt16remove_referenceIT_E4typeEOS6_
_ZSt4moveIRZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_EONSt16remove_referenceIT_E4typeEOS6_:
.LFB32712:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvED2Ev:
.LFB32715:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvED2Ev
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32713:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1837
	cmpl	$1, 16(%rbp)
	je	.L1838
	jmp	.L1842
.L1837:
	cmpq	$0, -8(%rbp)
	je	.L1841
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$16, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1841
.L1838:
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail33StorageEmptyBaseClassOptimizationIZ4mainEUlvE_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_
	jmp	.L1839
.L1841:
	nop
.L1839:
.L1842:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZ4mainEUlvE_EONSt16remove_referenceIT_E4typeEOS3_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZ4mainEUlvE_EONSt16remove_referenceIT_E4typeEOS3_
_ZSt4moveIRZ4mainEUlvE_EONSt16remove_referenceIT_E4typeEOS3_:
.LFB32717:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate6detail33StorageEmptyBaseClassOptimizationIZ4mainEUlvE_vEC2EOS2_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate6detail33StorageEmptyBaseClassOptimizationIZ4mainEUlvE_vEC2EOS2_
_ZN9QtPrivate6detail33StorageEmptyBaseClassOptimizationIZ4mainEUlvE_vEC2EOS2_:
.LFB32719:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRZ4mainEUlvE_EONSt16remove_referenceIT_E4typeEOS3_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNR9QtPrivate6detail14StorageByValueIM7QObjectFvvEvE6objectEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNR9QtPrivate6detail14StorageByValueIM7QObjectFvvEvE6objectEv
	.def	_ZNR9QtPrivate6detail14StorageByValueIM7QObjectFvvEvE6objectEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIM7QObjectFvvEvE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIM7QObjectFvvEvE6objectEv:
.LFB32721:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate15FunctionPointerIM7QObjectFvvEE4callINS_4ListIJEEEvEEvS3_PS1_PPv,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate15FunctionPointerIM7QObjectFvvEE4callINS_4ListIJEEEvEEvS3_PS1_PPv
	.def	_ZN9QtPrivate15FunctionPointerIM7QObjectFvvEE4callINS_4ListIJEEEvEEvS3_PS1_PPv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctionPointerIM7QObjectFvvEE4callINS_4ListIJEEEvEEvS3_PS1_PPv
_ZN9QtPrivate15FunctionPointerIM7QObjectFvvEE4callINS_4ListIJEEEvEEvS3_PS1_PPv:
.LFB32722:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$72, %rsp
	.seh_stackalloc	72
	leaq	64(%rsp), %rbp
	.seh_setframe	%rbp, 64
	.seh_endprologue
	movq	%rcx, %rbx
	movq	(%rbx), %rcx
	movq	8(%rbx), %rbx
	movq	%rcx, -16(%rbp)
	movq	%rbx, -8(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	-16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	movq	48(%rbp), %rcx
	movq	40(%rbp), %rdx
	leaq	-32(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPv
	nop
	addq	$72, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvED2Ev:
.LFB32725:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvED2Ev
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32723:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1851
	cmpl	$1, 16(%rbp)
	je	.L1852
	jmp	.L1856
.L1851:
	cmpq	$0, -8(%rbp)
	je	.L1855
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE0_clEvEUlvE_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$32, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1855
.L1852:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE0_clEvEUlvE_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZZ4mainENKUlvE0_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS2_PvPS8_
	jmp	.L1853
.L1855:
	nop
.L1853:
.L1856:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZZ4mainENKUlvE0_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS4_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZZ4mainENKUlvE0_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS4_
_ZSt4moveIRZZ4mainENKUlvE0_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS4_:
.LFB32727:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvED2Ev:
.LFB32730:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvED2Ev
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32728:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1861
	cmpl	$1, 16(%rbp)
	je	.L1862
	jmp	.L1866
.L1861:
	cmpq	$0, -8(%rbp)
	je	.L1865
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE0_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$32, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1865
.L1862:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZ4mainEUlvE0_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE0_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_
	jmp	.L1863
.L1865:
	nop
.L1863:
.L1866:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZ4mainEUlvE0_EONSt16remove_referenceIT_E4typeEOS3_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZ4mainEUlvE0_EONSt16remove_referenceIT_E4typeEOS3_
_ZSt4moveIRZ4mainEUlvE0_EONSt16remove_referenceIT_E4typeEOS3_:
.LFB32732:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvED2Ev:
.LFB32735:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_vED2Ev
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvED2Ev
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E:
	.space 1
	.text
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32733:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1871
	cmpl	$1, 16(%rbp)
	je	.L1872
	jmp	.L1876
.L1871:
	cmpq	$0, -8(%rbp)
	je	.L1875
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$48, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1875
.L1872:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_
	jmp	.L1873
.L1875:
	nop
.L1873:
.L1876:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS6_
_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS6_:
.LFB32738:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED2Ev:
.LFB32741:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_vED2Ev
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED2Ev
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E:
	.space 1
	.text
	.def	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32739:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1881
	cmpl	$1, 16(%rbp)
	je	.L1882
	jmp	.L1886
.L1881:
	cmpq	$0, -8(%rbp)
	je	.L1885
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$48, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1885
.L1882:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_
	jmp	.L1883
.L1885:
	nop
.L1883:
.L1886:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EONSt16remove_referenceIT_E4typeEOS6_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EONSt16remove_referenceIT_E4typeEOS6_
_ZSt4moveIRZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_EONSt16remove_referenceIT_E4typeEOS6_:
.LFB32744:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIRKZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS8_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIRKZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS8_E4typeE
_ZSt7forwardIRKZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS8_E4typeE:
.LFB32745:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_createIRKS6_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_createIRKS6_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_E9_M_createIRKS6_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE:
.LFB32746:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	movq	%rax, %rdx
	movl	$8, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRKZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EOT_RNSt16remove_referenceIS8_E4typeE
	movq	(%rax), %rax
	movq	%rax, (%rbx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNSt9_Any_data9_M_accessIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERT_v
_ZNSt9_Any_data9_M_accessIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_EERT_v:
.LFB32747:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIRKZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIRKZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE
_ZSt7forwardIRKZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE:
.LFB32748:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_createIRKS5_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_createIRKS5_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_E9_M_createIRKS5_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE:
.LFB32749:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	movq	%rax, %rdx
	movl	$16, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRKZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EOT_RNSt16remove_referenceIS7_E4typeE
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, (%rbx)
	movq	%rdx, 8(%rbx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNSt9_Any_data9_M_accessIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERT_v
_ZNSt9_Any_data9_M_accessIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_EERT_v:
.LFB32750:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_vE6objectEv:
.LFB32751:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_JbEE4callINS_4ListIJbEEEvEEvRS4_PvPSA_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_JbEE4callINS_4ListIJbEEEvEEvRS4_PvPSA_
_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_JbEE4callINS_4ListIJbEEEvEEvRS4_PvPSA_:
.LFB32752:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS8_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED2Ev:
.LFB32755:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate6detail14StorageByValueIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_vED2Ev
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED2Ev
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E:
	.space 1
	.text
	.def	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32753:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1904
	cmpl	$1, 16(%rbp)
	je	.L1905
	jmp	.L1909
.L1904:
	cmpq	$0, -8(%rbp)
	je	.L1908
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$88, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1908
.L1905:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_JEE4callINS_4ListIJEEEvEEvRS3_PvPS9_
	jmp	.L1906
.L1908:
	nop
.L1906:
.L1909:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EONSt16remove_referenceIT_E4typeEOS5_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EONSt16remove_referenceIT_E4typeEOS5_
_ZSt4moveIRZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_EONSt16remove_referenceIT_E4typeEOS5_:
.LFB32758:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIRKZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIRKZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
_ZSt7forwardIRKZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE:
.LFB32759:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_createIRKS4_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_createIRKS4_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_E9_M_createIRKS4_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE:
.LFB32760:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	movq	%rax, %rdx
	movl	$8, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRKZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EOT_RNSt16remove_referenceIS6_E4typeE
	movq	(%rax), %rax
	movq	%rax, (%rbx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNSt9_Any_data9_M_accessIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERT_v
_ZNSt9_Any_data9_M_accessIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_EERT_v:
.LFB32761:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIRKZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS5_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIRKZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS5_E4typeE
_ZSt7forwardIRKZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS5_E4typeE:
.LFB32762:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_createIRKS3_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_createIRKS3_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE
_ZNSt14_Function_base13_Base_managerIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_E9_M_createIRKS3_EEvRSt9_Any_dataOT_St17integral_constantIbLb1EE:
.LFB32763:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	movq	%rax, %rdx
	movl	$16, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIRKZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EOT_RNSt16remove_referenceIS5_E4typeE
	movq	8(%rax), %rdx
	movq	(%rax), %rax
	movq	%rax, (%rbx)
	movq	%rdx, 8(%rbx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNSt9_Any_data9_M_accessIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERT_v;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNSt9_Any_data9_M_accessIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERT_v
_ZNSt9_Any_data9_M_accessIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_EERT_v:
.LFB32764:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt9_Any_data9_M_accessEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvED2Ev:
.LFB32767:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE1_clEvEUlvE_vED2Ev
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvED2Ev
	.section .rdata,"dr"
_ZSt28is_member_function_pointer_vIZZ4mainENKUlvE1_clEvEUlvE_E:
	.space 1
	.text
	.def	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32765:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1924
	cmpl	$1, 16(%rbp)
	je	.L1925
	jmp	.L1929
.L1924:
	cmpq	$0, -8(%rbp)
	je	.L1928
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZZ4mainENKUlvE1_clEvEUlvE_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$88, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1928
.L1925:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE1_clEvEUlvE_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZZ4mainENKUlvE1_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS2_PvPS8_
	jmp	.L1926
.L1928:
	nop
.L1926:
.L1929:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZZ4mainENKUlvE1_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS4_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZZ4mainENKUlvE1_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS4_
_ZSt4moveIRZZ4mainENKUlvE1_clEvEUlvE_EONSt16remove_referenceIT_E4typeEOS4_:
.LFB32770:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvED2Ev;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvED2Ev
_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvED2Ev:
.LFB32773:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QSlotObjectBaseD2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvED1Ev;	.scl	3;	.type	32;	.endef
	.set	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvED1Ev,_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvED2Ev
	.def	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb
_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvE4implEiPNS_15QSlotObjectBaseEP7QObjectPPvPb:
.LFB32771:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movl	%ecx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 16(%rbp)
	je	.L1934
	cmpl	$1, 16(%rbp)
	je	.L1935
	jmp	.L1939
.L1934:
	cmpq	$0, -8(%rbp)
	je	.L1938
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate15QCallableObjectIZ4mainEUlvE1_NS_4ListIJEEEvED1Ev
	movq	-8(%rbp), %rax
	movl	$56, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	jmp	.L1938
.L1935:
	movq	-8(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNR9QtPrivate6detail14StorageByValueIZ4mainEUlvE1_vE6objectEv
	movq	%rax, %rcx
	movq	40(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, %r8
	movq	%rax, %rdx
	call	_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE1_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_
	jmp	.L1936
.L1938:
	nop
.L1936:
.L1939:
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt4moveIRZ4mainEUlvE1_EONSt16remove_referenceIT_E4typeEOS3_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRZ4mainEUlvE1_EONSt16remove_referenceIT_E4typeEOS3_
_ZSt4moveIRZ4mainEUlvE1_EONSt16remove_referenceIT_E4typeEOS3_:
.LFB32775:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt11__addressofI7QStringEPT_RS1_,"x"
	.linkonce discard
	.globl	_ZSt11__addressofI7QStringEPT_RS1_
	.def	_ZSt11__addressofI7QStringEPT_RS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt11__addressofI7QStringEPT_RS1_
_ZSt11__addressofI7QStringEPT_RS1_:
.LFB32790:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt8_DestroyI7QStringEvPT_,"x"
	.linkonce discard
	.globl	_ZSt8_DestroyI7QStringEvPT_
	.def	_ZSt8_DestroyI7QStringEvPT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8_DestroyI7QStringEvPT_
_ZSt8_DestroyI7QStringEvPT_:
.LFB32791:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE8relocateExPPKS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringE8relocateExPPKS0_
	.def	_ZN17QArrayDataPointerI7QStringE8relocateExPPKS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE8relocateExPPKS0_
_ZN17QArrayDataPointerI7QStringE8relocateExPPKS0_:
.LFB32803:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rcx
	movq	24(%rbp), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	addq	%rcx, %rax
	movq	%rax, -8(%rbp)
	movq	16(%rbp), %rax
	movq	16(%rax), %rdx
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	movq	-8(%rbp), %rcx
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN9QtPrivate20q_relocate_overlap_nI7QStringxEEvPT_T0_S3_
	cmpq	$0, 32(%rbp)
	je	.L1946
	movq	16(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivateL19q_points_into_rangeI17QArrayDataPointerI7QStringEPKS2_EEbRKT0_RKT_
	testb	%al, %al
	je	.L1946
	movl	$1, %eax
	jmp	.L1947
.L1946:
	movl	$0, %eax
.L1947:
	testb	%al, %al
	je	.L1948
	movq	32(%rbp), %rax
	movq	(%rax), %rcx
	movq	24(%rbp), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	leaq	(%rcx,%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, (%rax)
.L1948:
	movq	16(%rbp), %rax
	movq	-8(%rbp), %rdx
	movq	%rdx, 8(%rax)
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16QMovableArrayOpsI7QStringE10reallocateExN10QArrayData16AllocationOptionE,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QMovableArrayOpsI7QStringE10reallocateExN10QArrayData16AllocationOptionE
	.def	_ZN9QtPrivate16QMovableArrayOpsI7QStringE10reallocateExN10QArrayData16AllocationOptionE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QMovableArrayOpsI7QStringE10reallocateExN10QArrayData16AllocationOptionE
_ZN9QtPrivate16QMovableArrayOpsI7QStringE10reallocateExN10QArrayData16AllocationOptionE:
.LFB32804:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$64, %rsp
	.seh_stackalloc	64
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movl	%r8d, 32(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %r8
	movq	16(%rbp), %rax
	movq	(%rax), %rdx
	leaq	-16(%rbp), %rax
	movq	24(%rbp), %r9
	movl	32(%rbp), %ecx
	movl	%ecx, 32(%rsp)
	movq	%rax, %rcx
	call	_ZN15QTypedArrayDataI7QStringE19reallocateUnalignedEPS1_PS0_xN10QArrayData16AllocationOptionE
	movq	-8(%rbp), %rax
	testq	%rax, %rax
	jne	.L1950
	movq	__imp__Z9qBadAllocv(%rip), %rax
	call	*%rax
.L1950:
	movq	-16(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-8(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, 8(%rax)
	nop
	addq	$64, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt3getILy0EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_,"x"
	.linkonce discard
	.globl	_ZSt3getILy0EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_
	.def	_ZSt3getILy0EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt3getILy0EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_
_ZSt3getILy0EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_:
.LFB32806:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRSt4pairIP15QTypedArrayDataI7QStringEPS2_EEONSt16remove_referenceIT_E4typeEOS9_
	movq	%rax, %rcx
	call	_ZNSt10__pair_getILy0EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT_OSt4pairIS7_T0_E
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIRSt4pairIP15QTypedArrayDataI7QStringEPS2_EEONSt16remove_referenceIT_E4typeEOS9_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRSt4pairIP15QTypedArrayDataI7QStringEPS2_EEONSt16remove_referenceIT_E4typeEOS9_
	.def	_ZSt4moveIRSt4pairIP15QTypedArrayDataI7QStringEPS2_EEONSt16remove_referenceIT_E4typeEOS9_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRSt4pairIP15QTypedArrayDataI7QStringEPS2_EEONSt16remove_referenceIT_E4typeEOS9_
_ZSt4moveIRSt4pairIP15QTypedArrayDataI7QStringEPS2_EEONSt16remove_referenceIT_E4typeEOS9_:
.LFB32807:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt10__pair_getILy0EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT_OSt4pairIS7_T0_E,"x"
	.linkonce discard
	.globl	_ZNSt10__pair_getILy0EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT_OSt4pairIS7_T0_E
	.def	_ZNSt10__pair_getILy0EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT_OSt4pairIS7_T0_E;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt10__pair_getILy0EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT_OSt4pairIS7_T0_E
_ZNSt10__pair_getILy0EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT_OSt4pairIS7_T0_E:
.LFB32808:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIP15QTypedArrayDataI7QStringEEOT_RNSt16remove_referenceIS4_E4typeE
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt3getILy1EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_,"x"
	.linkonce discard
	.globl	_ZSt3getILy1EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_
	.def	_ZSt3getILy1EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt3getILy1EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_
_ZSt3getILy1EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_:
.LFB32809:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIRSt4pairIP15QTypedArrayDataI7QStringEPS2_EEONSt16remove_referenceIT_E4typeEOS9_
	movq	%rax, %rcx
	call	_ZNSt10__pair_getILy1EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT0_OSt4pairIT_S7_E
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt10__pair_getILy1EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT0_OSt4pairIT_S7_E,"x"
	.linkonce discard
	.globl	_ZNSt10__pair_getILy1EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT0_OSt4pairIT_S7_E
	.def	_ZNSt10__pair_getILy1EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT0_OSt4pairIT_S7_E;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt10__pair_getILy1EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT0_OSt4pairIT_S7_E
_ZNSt10__pair_getILy1EE10__move_getIP15QTypedArrayDataI7QStringEPS3_EEOT0_OSt4pairIT_S7_E:
.LFB32810:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIP7QStringEOT_RNSt16remove_referenceIS2_E4typeE
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringE12allocateGrowERKS1_xN10QArrayData14GrowthPositionE,"x"
	.linkonce discard
	.globl	_ZN17QArrayDataPointerI7QStringE12allocateGrowERKS1_xN10QArrayData14GrowthPositionE
	.def	_ZN17QArrayDataPointerI7QStringE12allocateGrowERKS1_xN10QArrayData14GrowthPositionE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringE12allocateGrowERKS1_xN10QArrayData14GrowthPositionE
_ZN17QArrayDataPointerI7QStringE12allocateGrowERKS1_xN10QArrayData14GrowthPositionE:
.LFB32805:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$120, %rsp
	.seh_stackalloc	120
	leaq	112(%rsp), %rbp
	.seh_setframe	%rbp, 112
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movl	%r9d, 56(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE22constAllocatedCapacityEv
	movq	%rax, -64(%rbp)
	movq	40(%rbp), %rax
	leaq	16(%rax), %rcx
	leaq	-64(%rbp), %rax
	movq	%rax, %rdx
	call	_Z4qMaxIxERKT_S2_S2_
	movq	(%rax), %rdx
	movq	48(%rbp), %rax
	addq	%rdx, %rax
	movq	%rax, -8(%rbp)
	cmpl	$0, 56(%rbp)
	jne	.L1962
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE14freeSpaceAtEndEv
	jmp	.L1963
.L1962:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv
.L1963:
	subq	%rax, -8(%rbp)
	movq	-8(%rbp), %rdx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE14detachCapacityEx
	movq	%rax, -16(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE22constAllocatedCapacityEv
	cmpq	%rax, -16(%rbp)
	setg	%al
	movb	%al, -17(%rbp)
	cmpb	$0, -17(%rbp)
	je	.L1964
	movl	$0, %ecx
	jmp	.L1965
.L1964:
	movl	$1, %ecx
.L1965:
	leaq	-80(%rbp), %rax
	movq	-16(%rbp), %rdx
	movl	%ecx, %r8d
	movq	%rax, %rcx
	call	_ZN15QTypedArrayDataI7QStringE8allocateExN10QArrayData16AllocationOptionE
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt3getILy0EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_
	movq	%rax, -32(%rbp)
	leaq	-80(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt3getILy1EP15QTypedArrayDataI7QStringEPS1_EONSt13tuple_elementIXT_ESt4pairIT0_T1_EE4typeEOS9_
	movq	%rax, -40(%rbp)
	movq	-32(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1966
	movq	-40(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L1966
	movl	$1, %eax
	jmp	.L1967
.L1966:
	movl	$0, %eax
.L1967:
	movb	%al, -41(%rbp)
	movzbl	-41(%rbp), %eax
	xorl	$1, %eax
	testb	%al, %al
	je	.L1968
	movq	-40(%rbp), %rax
	movq	(%rax), %rcx
	movq	-32(%rbp), %rax
	movq	(%rax), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r9d
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEC1EP15QTypedArrayDataIS0_EPS0_x
	jmp	.L1972
.L1968:
	cmpl	$1, 56(%rbp)
	jne	.L1970
	movq	-32(%rbp), %rax
	movq	(%rax), %rax
	movq	8(%rax), %rdx
	movq	40(%rbp), %rax
	movq	16(%rax), %rax
	subq	%rax, %rdx
	movq	%rdx, %rax
	subq	48(%rbp), %rax
	movq	%rax, %rdx
	shrq	$63, %rdx
	addq	%rdx, %rax
	sarq	%rax
	movq	%rax, -56(%rbp)
	movl	$0, -48(%rbp)
	leaq	-56(%rbp), %rdx
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_Z4qMaxIixEN11QTypeTraits6detail8PromotedIT_T0_NSt9enable_ifIXaaaaaaaaaaaaaa15is_arithmetic_vIS3_E15is_arithmetic_vIS4_Eeq19is_floating_point_vIS3_E19is_floating_point_vIS4_Eeq11is_signed_vIS3_E11is_signed_vIS4_Ent9is_same_vIS3_bEnt9is_same_vIS4_bEnt9is_same_vIS3_cEnt9is_same_vIS4_cEEvE4typeEE4typeERKS3_RKS4_
	movq	48(%rbp), %rdx
	addq	%rdx, %rax
	jmp	.L1971
.L1970:
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE16freeSpaceAtBeginEv
.L1971:
	movq	-40(%rbp), %rdx
	movq	(%rdx), %rdx
	movq	%rax, %rcx
	movq	%rcx, %rax
	addq	%rax, %rax
	addq	%rcx, %rax
	salq	$3, %rax
	addq	%rax, %rdx
	movq	-40(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-32(%rbp), %rax
	movq	(%rax), %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE5flagsEv
	movl	%eax, 4(%rbx)
	movq	-40(%rbp), %rax
	movq	(%rax), %rcx
	movq	-32(%rbp), %rax
	movq	(%rax), %rdx
	movq	32(%rbp), %rax
	movl	$0, %r9d
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringEC1EP15QTypedArrayDataIS0_EPS0_x
.L1972:
	movq	32(%rbp), %rax
	addq	$120, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16QGenericArrayOpsI7QStringE10moveAppendEPS1_S3_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10moveAppendEPS1_S3_
	.def	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10moveAppendEPS1_S3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16QGenericArrayOpsI7QStringE10moveAppendEPS1_S3_
_ZN9QtPrivate16QGenericArrayOpsI7QStringE10moveAppendEPS1_S3_:
.LFB32811:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	40(%rbp), %rax
	cmpq	48(%rbp), %rax
	je	.L1978
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerI7QStringE5beginEv
	movq	%rax, -8(%rbp)
	jmp	.L1976
.L1977:
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	movq	%rax, %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	movq	%rax, %rdx
	movq	-8(%rbp), %rax
	addq	%rdx, %rax
	movq	%rax, %rdx
	movl	$24, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt4moveIR7QStringEONSt16remove_referenceIT_E4typeEOS3_
	movq	%rax, %rdx
	movq	%rbx, %rcx
	call	_ZN7QStringC1EOS_
	addq	$24, 40(%rbp)
	movq	32(%rbp), %rax
	movq	16(%rax), %rax
	leaq	1(%rax), %rdx
	movq	32(%rbp), %rax
	movq	%rdx, 16(%rax)
.L1976:
	movq	40(%rbp), %rax
	cmpq	48(%rbp), %rax
	jb	.L1977
	jmp	.L1973
.L1978:
	nop
.L1973:
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EEC2Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EEC2Ev
	.def	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EEC2Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EEC2Ev
_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EEC2Ev:
.LFB32843:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	leaq	16+_ZTVSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE(%rip), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	movl	$1, 8(%rax)
	movq	16(%rbp), %rax
	movl	$1, 12(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEED2Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEED2Ev
	.def	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEED2Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEED2Ev
_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEED2Ev:
.LFB32906:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEC1ERS5_PS4_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEC1ERS5_PS4_
	.def	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEC1ERS5_PS4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEC1ERS5_PS4_
_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEC1ERS5_PS4_:
.LFB32911:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt11__addressofISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEPT_RS6_
	movq	16(%rbp), %rdx
	movq	%rax, (%rdx)
	movq	16(%rbp), %rax
	movq	32(%rbp), %rdx
	movq	%rdx, 8(%rax)
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt12__to_addressISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEPT_S6_,"x"
	.linkonce discard
	.globl	_ZSt12__to_addressISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEPT_S6_
	.def	_ZSt12__to_addressISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEPT_S6_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt12__to_addressISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEPT_S6_
_ZSt12__to_addressISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEPT_S6_:
.LFB32913:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_ImplC1ES0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_ImplC1ES0_
	.def	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_ImplC1ES0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_ImplC1ES0_
_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_ImplC1ES0_:
.LFB32916:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	leaq	24(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EEC2ERKS0_
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9__gnu_cxx16__aligned_bufferIbE6_M_ptrEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9__gnu_cxx16__aligned_bufferIbE6_M_ptrEv
	.def	_ZN9__gnu_cxx16__aligned_bufferIbE6_M_ptrEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9__gnu_cxx16__aligned_bufferIbE6_M_ptrEv
_ZN9__gnu_cxx16__aligned_bufferIbE6_M_ptrEv:
.LFB32918:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9__gnu_cxx16__aligned_bufferIbE7_M_addrEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSD_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSD_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSD_PPvENKUlvE_clEv:
.LFB32920:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	16(%rbp), %rdx
	movq	8(%rdx), %rdx
	movq	(%rdx), %rdx
	addq	$8, %rdx
	movq	(%rdx), %rdx
	movzbl	(%rdx), %edx
	movzbl	%dl, %edx
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlbE_clEb
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSE_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSD_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSD_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSD_PPv:
.LFB32919:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSF_PPvEUlvE_EEvSJ_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_vE6objectEv:
.LFB32923:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_JEE4callINS_4ListIJEEEvEEvRS9_PvPSF_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_JEE4callINS_4ListIJEEEvEEvRS9_PvPSF_
_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_JEE4callINS_4ListIJEEEvEEvRS9_PvPSF_:
.LFB32924:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSD_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_vE6objectEv:
.LFB32925:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_
_ZN9QtPrivate15FunctorCallableIZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_:
.LFB32926:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS8_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail33StorageEmptyBaseClassOptimizationIZ4mainEUlvE_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail33StorageEmptyBaseClassOptimizationIZ4mainEUlvE_vE6objectEv
_ZNR9QtPrivate6detail33StorageEmptyBaseClassOptimizationIZ4mainEUlvE_vE6objectEv:
.LFB32927:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_
_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_:
.LFB32928:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS5_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPvENKUlvE_clEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPvENKUlvE_clEv
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPvENKUlvE_clEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPvENKUlvE_clEv:
.LFB32930:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	movq	(%rax), %rax
	andl	$1, %eax
	testq	%rax, %rax
	je	.L2000
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	movq	8(%rax), %rax
	addq	%rdx, %rax
	movq	(%rax), %rdx
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	movq	(%rax), %rax
	subq	$1, %rax
	addq	%rdx, %rax
	movq	(%rax), %rax
	jmp	.L2001
.L2000:
	movq	16(%rbp), %rax
	movq	8(%rax), %rax
	movq	(%rax), %rax
.L2001:
	movq	16(%rbp), %rdx
	movq	(%rdx), %rdx
	movq	(%rdx), %rcx
	movq	16(%rbp), %rdx
	movq	8(%rdx), %rdx
	movq	8(%rdx), %rdx
	addq	%rcx, %rdx
	movq	%rdx, %rcx
	call	*%rax
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPv,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPv
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPv:
.LFB32929:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$88, %rsp
	.seh_stackalloc	88
	leaq	80(%rsp), %rbp
	.seh_setframe	%rbp, 80
	.seh_endprologue
	movq	%rcx, %rbx
	movq	(%rbx), %rcx
	movq	8(%rbx), %rbx
	movq	%rcx, -48(%rbp)
	movq	%rbx, -40(%rbp)
	movq	%rdx, 40(%rbp)
	movq	%r8, 48(%rbp)
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate16assertObjectTypeI7QObjectEEvPS1_
	leaq	40(%rbp), %rax
	movq	%rax, -32(%rbp)
	leaq	-48(%rbp), %rax
	movq	%rax, -24(%rbp)
	leaq	48(%rbp), %rax
	movq	%rax, -16(%rbp)
	movq	48(%rbp), %rax
	leaq	-32(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES9_PS7_PPvEUlvE_EEvSD_OT0_
	nop
	addq	$88, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE0_clEvEUlvE_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE0_clEvEUlvE_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE0_clEvEUlvE_vE6objectEv:
.LFB32933:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZZ4mainENKUlvE0_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS2_PvPS8_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZZ4mainENKUlvE0_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS2_PvPS8_
_ZN9QtPrivate15FunctorCallableIZZ4mainENKUlvE0_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS2_PvPS8_:
.LFB32934:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS6_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZ4mainEUlvE0_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZ4mainEUlvE0_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZ4mainEUlvE0_vE6objectEv:
.LFB32935:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE0_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE0_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_
_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE0_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_:
.LFB32936:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS5_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_vE6objectEv:
.LFB32937:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_
_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_:
.LFB32938:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS8_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_vE6objectEv:
.LFB32939:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_
_ZN9QtPrivate15FunctorCallableIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_JEE4callINS_4ListIJEEEvEEvRS4_PvPSA_:
.LFB32940:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS8_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS8_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS8_PPvENKUlvE_clEv:
.LFB32942:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	16(%rbp), %rdx
	movq	8(%rdx), %rdx
	movq	(%rdx), %rdx
	addq	$8, %rdx
	movq	(%rdx), %rdx
	movzbl	(%rdx), %edx
	movzbl	%dl, %edx
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEb
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS9_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS8_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS8_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS8_PPv:
.LFB32941:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERSA_PPvEUlvE_EEvSE_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_vE6objectEv:
.LFB32945:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_JEE4callINS_4ListIJEEEvEEvRS3_PvPS9_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_JEE4callINS_4ListIJEEEvEEvRS3_PvPS9_
_ZN9QtPrivate15FunctorCallableIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_JEE4callINS_4ListIJEEEvEEvRS3_PvPS9_:
.LFB32946:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS7_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE1_clEvEUlvE_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE1_clEvEUlvE_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZZ4mainENKUlvE1_clEvEUlvE_vE6objectEv:
.LFB32947:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZZ4mainENKUlvE1_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS2_PvPS8_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZZ4mainENKUlvE1_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS2_PvPS8_
_ZN9QtPrivate15FunctorCallableIZZ4mainENKUlvE1_clEvEUlvE_JEE4callINS_4ListIJEEEvEEvRS2_PvPS8_:
.LFB32948:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS6_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZNR9QtPrivate6detail14StorageByValueIZ4mainEUlvE1_vE6objectEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZNR9QtPrivate6detail14StorageByValueIZ4mainEUlvE1_vE6objectEv
_ZNR9QtPrivate6detail14StorageByValueIZ4mainEUlvE1_vE6objectEv:
.LFB32949:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE1_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE1_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_
_ZN9QtPrivate15FunctorCallableIZ4mainEUlvE1_JEE4callINS_4ListIJEEEvEEvRS1_PvPS7_:
.LFB32950:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS5_PPv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate20q_relocate_overlap_nI7QStringxEEvPT_T0_S3_,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate20q_relocate_overlap_nI7QStringxEEvPT_T0_S3_
	.def	_ZN9QtPrivate20q_relocate_overlap_nI7QStringxEEvPT_T0_S3_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate20q_relocate_overlap_nI7QStringxEEvPT_T0_S3_
_ZN9QtPrivate20q_relocate_overlap_nI7QStringxEEvPT_T0_S3_:
.LFB32966:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	cmpq	$0, 24(%rbp)
	je	.L2032
	movq	16(%rbp), %rax
	cmpq	32(%rbp), %rax
	je	.L2032
	cmpq	$0, 16(%rbp)
	je	.L2032
	cmpq	$0, 32(%rbp)
	je	.L2032
	movq	24(%rbp), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	movq	%rax, %rcx
	movq	16(%rbp), %rdx
	movq	32(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	memmove
	jmp	.L2028
.L2032:
	nop
.L2028:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN9QtPrivateL19q_points_into_rangeI17QArrayDataPointerI7QStringEPKS2_EEbRKT0_RKT_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL19q_points_into_rangeI17QArrayDataPointerI7QStringEPKS2_EEbRKT0_RKT_
_ZN9QtPrivateL19q_points_into_rangeI17QArrayDataPointerI7QStringEPKS2_EEbRKT0_RKT_:
.LFB32967:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rdi
	.seh_pushreg	%rdi
	pushq	%rsi
	.seh_pushreg	%rsi
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$120, %rsp
	.seh_stackalloc	120
	leaq	112(%rsp), %rbp
	.seh_setframe	%rbp, 112
	.seh_endprologue
	movq	%rcx, 48(%rbp)
	movq	%rdx, 56(%rbp)
	movq	56(%rbp), %rax
	movq	%rax, -56(%rbp)
	movq	-56(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE4dataEv
	movq	%rax, %rsi
	nop
	movq	56(%rbp), %rax
	movq	%rax, -48(%rbp)
	movq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE3endEv
	movq	%rax, %rbx
	nop
	movq	56(%rbp), %rax
	movq	%rax, -40(%rbp)
	movq	-40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE5beginEv
	nop
	movq	%rax, -64(%rbp)
	movq	%rbx, -16(%rbp)
	nop
	movq	-64(%rbp), %rax
	movq	%rax, -24(%rbp)
	movq	-16(%rbp), %rax
	movq	%rax, -32(%rbp)
	movq	-32(%rbp), %rax
	subq	-24(%rbp), %rax
	sarq	$3, %rax
	movq	%rax, %rdx
	movabsq	$-6148914691236517205, %rax
	imulq	%rdx, %rax
	nop
	movq	%rax, %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	leaq	(%rsi,%rax), %rbx
	movq	56(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE4dataEv
	movq	%rax, %rdx
	nop
	movq	48(%rbp), %rax
	movq	(%rax), %rax
	movl	%edi, %r9d
	movq	%rbx, %r8
	movq	%rax, %rcx
	call	_ZN9QtPrivateL19q_points_into_rangeI7QStringSt4lessIvEEEbPKT_S6_S6_T0_
	addq	$120, %rsp
	popq	%rbx
	popq	%rsi
	popq	%rdi
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN15QTypedArrayDataI7QStringE19reallocateUnalignedEPS1_PS0_xN10QArrayData16AllocationOptionE,"x"
	.linkonce discard
	.globl	_ZN15QTypedArrayDataI7QStringE19reallocateUnalignedEPS1_PS0_xN10QArrayData16AllocationOptionE
	.def	_ZN15QTypedArrayDataI7QStringE19reallocateUnalignedEPS1_PS0_xN10QArrayData16AllocationOptionE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN15QTypedArrayDataI7QStringE19reallocateUnalignedEPS1_PS0_xN10QArrayData16AllocationOptionE
_ZN15QTypedArrayDataI7QStringE19reallocateUnalignedEPS1_PS0_xN10QArrayData16AllocationOptionE:
.LFB32968:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$80, %rsp
	.seh_stackalloc	80
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	leaq	-32(%rbp), %rax
	movq	32(%rbp), %r8
	movq	24(%rbp), %rdx
	movl	48(%rbp), %ecx
	movl	%ecx, 40(%rsp)
	movq	40(%rbp), %rcx
	movq	%rcx, 32(%rsp)
	movl	$24, %r9d
	movq	%rax, %rcx
	movq	__imp__ZN10QArrayData19reallocateUnalignedEPS_PvxxNS_16AllocationOptionE(%rip), %rax
	call	*%rax
	movq	-32(%rbp), %rax
	movq	%rax, -16(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
	leaq	-8(%rbp), %rcx
	leaq	-16(%rbp), %rdx
	movq	16(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNSt4pairIP15QTypedArrayDataI7QStringEPS1_EC1IS3_S4_Lb1EEEOT_OT0_
	movq	16(%rbp), %rax
	addq	$80, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE14detachCapacityEx,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE14detachCapacityEx
	.def	_ZNK17QArrayDataPointerI7QStringE14detachCapacityEx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE14detachCapacityEx
_ZNK17QArrayDataPointerI7QStringE14detachCapacityEx:
.LFB32969:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	je	.L2045
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	movq	24(%rbp), %rax
	movq	%rax, %rdx
	call	_ZNK10QArrayData14detachCapacityEx
	jmp	.L2047
.L2045:
	movq	24(%rbp), %rax
.L2047:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN17QArrayDataPointerI7QStringEC1EP15QTypedArrayDataIS0_EPS0_x,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerI7QStringEC1EP15QTypedArrayDataIS0_EPS0_x
	.def	_ZN17QArrayDataPointerI7QStringEC1EP15QTypedArrayDataIS0_EPS0_x;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerI7QStringEC1EP15QTypedArrayDataIS0_EPS0_x
_ZN17QArrayDataPointerI7QStringEC1EP15QTypedArrayDataIS0_EPS0_x:
.LFB32972:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	movq	16(%rbp), %rax
	movq	24(%rbp), %rdx
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	movq	32(%rbp), %rdx
	movq	%rdx, 8(%rax)
	movq	16(%rbp), %rax
	movq	40(%rbp), %rdx
	movq	%rdx, 16(%rax)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EEC2ERKS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EEC2ERKS0_
	.def	_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EEC2ERKS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EEC2ERKS0_
_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EEC2ERKS0_:
.LFB32984:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE8allocateEyPKv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE8allocateEyPKv
	.def	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE8allocateEyPKv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE8allocateEyPKv
_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE8allocateEyPKv:
.LFB33006:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -8(%rbp)
	movabsq	$384307168202282325, %rax
	cmpq	24(%rbp), %rax
	setb	%al
	movzbl	%al, %eax
	testl	%eax, %eax
	setne	%al
	testb	%al, %al
	je	.L2052
	movabsq	$768614336404564650, %rax
	cmpq	24(%rbp), %rax
	jnb	.L2053
	call	_ZSt28__throw_bad_array_new_lengthv
.L2053:
	call	_ZSt17__throw_bad_allocv
.L2052:
	movq	24(%rbp), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	movq	%rax, %rcx
	call	_Znwy
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt11__addressofISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEPT_RS6_,"x"
	.linkonce discard
	.globl	_ZSt11__addressofISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEPT_RS6_
	.def	_ZSt11__addressofISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEPT_RS6_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt11__addressofISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEPT_RS6_
_ZSt11__addressofISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEPT_RS6_:
.LFB33007:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE10deallocateEPS4_y,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE10deallocateEPS4_y
	.def	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE10deallocateEPS4_y;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE10deallocateEPS4_y
_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEE10deallocateEPS4_y:
.LFB33008:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	movq	%rax, %rdx
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZdlPvy
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt10_ConstructIbJbEEvPT_DpOT0_,"x"
	.linkonce discard
	.globl	_ZSt10_ConstructIbJbEEvPT_DpOT0_
	.def	_ZSt10_ConstructIbJbEEvPT_DpOT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt10_ConstructIbJbEEvPT_DpOT0_
_ZSt10_ConstructIbJbEEvPT_DpOT0_:
.LFB33009:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$40, %rsp
	.seh_stackalloc	40
	leaq	32(%rsp), %rbp
	.seh_setframe	%rbp, 32
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	%rdx, 40(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rdx
	movl	$1, %ecx
	call	_ZnwyPv
	movq	%rax, %rbx
	movq	40(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIbEOT_RNSt16remove_referenceIS0_E4typeE
	movzbl	(%rax), %eax
	movb	%al, (%rbx)
	nop
	addq	$40, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9__gnu_cxx16__aligned_bufferIbE7_M_addrEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN9__gnu_cxx16__aligned_bufferIbE7_M_addrEv
	.def	_ZN9__gnu_cxx16__aligned_bufferIbE7_M_addrEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9__gnu_cxx16__aligned_bufferIbE7_M_addrEv
_ZN9__gnu_cxx16__aligned_bufferIbE7_M_addrEv:
.LFB33010:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSF_PPvEUlvE_EEvSJ_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSF_PPvEUlvE_EEvSJ_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSF_PPvEUlvE_EEvSJ_OT0_:
.LFB33011:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSE_PPvEUlvE_EOT_RNSt16remove_referenceISK_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSD_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSD_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSD_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSD_PPvENKUlvE_clEv:
.LFB33013:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEENKUlvE1_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSE_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSD_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSD_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSD_PPv:
.LFB33012:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSF_PPvEUlvE_EEvSJ_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS8_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS8_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS8_PPvENKUlvE_clEv:
.LFB33017:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS9_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS8_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS8_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS8_PPv:
.LFB33016:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERSA_PPvEUlvE_EEvSE_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS5_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS5_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS5_PPvENKUlvE_clEv:
.LFB33021:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZ4mainENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE_E4callERS6_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS5_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS5_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS5_PPv:
.LFB33020:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS7_PPvEUlvE_EEvSB_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate16assertObjectTypeI7QObjectEEvPS1_,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate16assertObjectTypeI7QObjectEEvPS1_
	.def	_ZN9QtPrivate16assertObjectTypeI7QObjectEEvPS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate16assertObjectTypeI7QObjectEEvPS1_
_ZN9QtPrivate16assertObjectTypeI7QObjectEEvPS1_:
.LFB33024:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$16, %rsp
	.seh_stackalloc	16
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	addq	$16, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES9_PS7_PPvEUlvE_EEvSD_OT0_,"x"
	.linkonce discard
	.globl	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES9_PS7_PPvEUlvE_EEvSD_OT0_
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES9_PS7_PPvEUlvE_EEvSD_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES9_PS7_PPvEUlvE_EEvSD_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES9_PS7_PPvEUlvE_EEvSD_OT0_:
.LFB33034:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvM7QObjectFvvEE4callES8_PS6_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvM7QObjectFvvEE4callES7_PS5_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS6_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS6_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS6_PPvENKUlvE_clEv:
.LFB33036:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZZ4mainENKUlvE0_clEvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS7_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS6_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS6_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS6_PPv:
.LFB33035:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS8_PPvEUlvE_EEvSC_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS5_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS5_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS5_PPvENKUlvE_clEv:
.LFB33040:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZ4mainENKUlvE0_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE0_E4callERS6_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS5_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS5_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS5_PPv:
.LFB33039:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS7_PPvEUlvE_EEvSB_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS8_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS8_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS8_PPvENKUlvE_clEv:
.LFB33044:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS9_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS8_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS8_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS8_PPv:
.LFB33043:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERSA_PPvEUlvE_EEvSE_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPvENKUlvE_clEv:
.LFB33048:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvENKUlvE0_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS9_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPv:
.LFB33047:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERSA_PPvEUlvE_EEvSE_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERSA_PPvEUlvE_EEvSE_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERSA_PPvEUlvE_EEvSE_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERSA_PPvEUlvE_EEvSE_OT0_:
.LFB33051:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS8_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS7_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS7_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS7_PPvENKUlvE_clEv:
.LFB33053:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS7_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS7_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS7_PPv:
.LFB33052:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS9_PPvEUlvE_EEvSD_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS6_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS6_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS6_PPvENKUlvE_clEv:
.LFB33057:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZZ4mainENKUlvE1_clEvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS7_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS6_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS6_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS6_PPv:
.LFB33056:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS8_PPvEUlvE_EEvSC_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.align 2
	.def	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS5_PPvENKUlvE_clEv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS5_PPvENKUlvE_clEv
_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS5_PPvENKUlvE_clEv:
.LFB33061:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZZ4mainENKUlvE1_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
_ZSt22is_nothrow_invocable_vIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE1_E4callERS6_PPvEUlvE_JEE:
	.space 1
	.text
	.def	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS5_PPv;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS5_PPv
_ZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS5_PPv:
.LFB33060:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, -16(%rbp)
	leaq	24(%rbp), %rax
	movq	%rax, -8(%rbp)
	movq	24(%rbp), %rax
	leaq	-16(%rbp), %rdx
	movq	%rax, %rcx
	call	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS7_PPvEUlvE_EEvSB_OT0_
	nop
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivateL19q_points_into_rangeI7QStringSt4lessIvEEEbPKT_S6_S6_T0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivateL19q_points_into_rangeI7QStringSt4lessIvEEEbPKT_S6_S6_T0_
_ZN9QtPrivateL19q_points_into_rangeI7QStringSt4lessIvEEEbPKT_S6_S6_T0_:
.LFB33070:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	24(%rbp), %rcx
	movq	16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNKSt4lessIvEclIK7QStringS3_EEbPT_PT0_
	xorl	$1, %eax
	testb	%al, %al
	je	.L2097
	movq	32(%rbp), %rcx
	movq	16(%rbp), %rdx
	leaq	40(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNKSt4lessIvEclIK7QStringS3_EEbPT_PT0_
	testb	%al, %al
	je	.L2097
	movl	$1, %eax
	jmp	.L2098
.L2097:
	movl	$0, %eax
.L2098:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSE_PPvEUlvE_EOT_RNSt16remove_referenceISK_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSE_PPvEUlvE_EOT_RNSt16remove_referenceISK_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlbE_E4callERSE_PPvEUlvE_EOT_RNSt16remove_referenceISK_E4typeE:
.LFB33085:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSF_PPvEUlvE_EEvSJ_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSF_PPvEUlvE_EEvSJ_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSF_PPvEUlvE_EEvSJ_OT0_:
.LFB33086:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSE_PPvEUlvE_EOT_RNSt16remove_referenceISK_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSD_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERSA_PPvEUlvE_EEvSE_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERSA_PPvEUlvE_EEvSE_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERSA_PPvEUlvE_EEvSE_OT0_:
.LFB33087:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS8_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS7_PPvEUlvE_EEvSB_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS7_PPvEUlvE_EEvSB_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS7_PPvEUlvE_EEvSB_OT0_:
.LFB33088:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE_E4callERS5_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvM7QObjectFvvEE4callES8_PS6_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvM7QObjectFvvEE4callES8_PS6_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvM7QObjectFvvEE4callES8_PS6_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvM7QObjectFvvEE4callES8_PS6_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvM7QObjectFvvEE4callES8_PS6_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE:
.LFB33089:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS8_PPvEUlvE_EEvSC_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS8_PPvEUlvE_EEvSC_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS8_PPvEUlvE_EEvSC_OT0_:
.LFB33090:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS7_PPvEUlvE_EOT_RNSt16remove_referenceISD_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS6_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS7_PPvEUlvE_EEvSB_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS7_PPvEUlvE_EEvSB_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS7_PPvEUlvE_EEvSB_OT0_:
.LFB33091:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE0_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE0_E4callERS5_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERSA_PPvEUlvE_EEvSE_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERSA_PPvEUlvE_EEvSE_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERSA_PPvEUlvE_EEvSE_OT0_:
.LFB33092:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS8_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERSA_PPvEUlvE_EEvSE_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERSA_PPvEUlvE_EEvSE_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERSA_PPvEUlvE_EEvSE_OT0_:
.LFB33093:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJLy0EEENS0_4ListIJbEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvEUlbE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE:
.LFB33094:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS9_PPvEUlvE_EEvSD_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS9_PPvEUlvE_EEvSD_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS9_PPvEUlvE_EEvSD_OT0_:
.LFB33095:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS7_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS8_PPvEUlvE_EEvSC_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS8_PPvEUlvE_EEvSC_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS8_PPvEUlvE_EEvSC_OT0_:
.LFB33096:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS7_PPvEUlvE_EOT_RNSt16remove_referenceISD_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS6_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS7_PPvEUlvE_EEvSB_OT0_;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS7_PPvEUlvE_EEvSB_OT0_
_ZN9QtPrivate15FunctorCallBase13call_internalIvZNS_11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS7_PPvEUlvE_EEvSB_OT0_:
.LFB33097:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	24(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE1_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE
	movq	%rax, %rcx
	call	_ZZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS_4ListIJEEEvZ4mainEUlvE1_E4callERS5_PPvENKUlvE_clEv
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE5beginEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE5beginEv
	.def	_ZNK17QArrayDataPointerI7QStringE5beginEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE5beginEv
_ZNK17QArrayDataPointerI7QStringE5beginEv:
.LFB33098:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE4dataEv
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNK17QArrayDataPointerI7QStringE3endEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNK17QArrayDataPointerI7QStringE3endEv
	.def	_ZNK17QArrayDataPointerI7QStringE3endEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNK17QArrayDataPointerI7QStringE3endEv
_ZNK17QArrayDataPointerI7QStringE3endEv:
.LFB33099:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNK17QArrayDataPointerI7QStringE4dataEv
	movq	%rax, %rdx
	movq	16(%rbp), %rax
	movq	16(%rax), %rax
	movq	%rax, %rcx
	movq	%rcx, %rax
	addq	%rax, %rax
	addq	%rcx, %rax
	salq	$3, %rax
	addq	%rdx, %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt4lessIvEclIK7QStringS3_EEbPT_PT0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt4lessIvEclIK7QStringS3_EEbPT_PT0_
	.def	_ZNKSt4lessIvEclIK7QStringS3_EEbPT_PT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt4lessIvEclIK7QStringS3_EEbPT_PT0_
_ZNKSt4lessIvEclIK7QStringS3_EEbPT_PT0_:
.LFB33102:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	32(%rbp), %rcx
	movq	24(%rbp), %rdx
	leaq	-1(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNKSt4lessIPK7QStringEclES2_S2_
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.text
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSE_PPvEUlvE_EOT_RNSt16remove_referenceISK_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSE_PPvEUlvE_EOT_RNSt16remove_referenceISK_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_130maybeShowImportantAnnouncementEP7QWidgetRKSt8functionIFvvEEEUlvE1_E4callERSE_PPvEUlvE_EOT_RNSt16remove_referenceISK_E4typeE:
.LFB33107:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZN12_GLOBAL__N_117maybeCheckUpdatesEP7QWidgetEUlvE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE:
.LFB33108:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE:
.LFB33109:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS7_PPvEUlvE_EOT_RNSt16remove_referenceISD_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS7_PPvEUlvE_EOT_RNSt16remove_referenceISD_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE0_clEvEUlvE_E4callERS7_PPvEUlvE_EOT_RNSt16remove_referenceISD_E4typeE:
.LFB33110:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE0_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE0_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE0_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE:
.LFB33111:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE:
.LFB33112:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE_clEvEUlvE0_E4callERS9_PPvEUlvE_EOT_RNSt16remove_referenceISF_E4typeE:
.LFB33113:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE0_E4callERS8_PPvEUlvE_EOT_RNSt16remove_referenceISE_E4typeE:
.LFB33114:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS7_PPvEUlvE_EOT_RNSt16remove_referenceISD_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS7_PPvEUlvE_EOT_RNSt16remove_referenceISD_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZZ4mainENKUlvE1_clEvEUlvE_E4callERS7_PPvEUlvE_EOT_RNSt16remove_referenceISD_E4typeE:
.LFB33115:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.def	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE1_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE;	.scl	3;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE1_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE
_ZSt7forwardIZN9QtPrivate11FunctorCallISt16integer_sequenceIyJEENS0_4ListIJEEEvZ4mainEUlvE1_E4callERS6_PPvEUlvE_EOT_RNSt16remove_referenceISC_E4typeE:
.LFB33116:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNKSt4lessIPK7QStringEclES2_S2_,"x"
	.linkonce discard
	.align 2
	.globl	_ZNKSt4lessIPK7QStringEclES2_S2_
	.def	_ZNKSt4lessIPK7QStringEclES2_S2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNKSt4lessIPK7QStringEclES2_S2_
_ZNKSt4lessIPK7QStringEclES2_S2_:
.LFB33117:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	call	_ZSt23__is_constant_evaluatedv
	testb	%al, %al
	je	.L2143
	movq	24(%rbp), %rax
	cmpq	32(%rbp), %rax
	setb	%al
	jmp	.L2144
.L2143:
	movq	24(%rbp), %rdx
	movq	32(%rbp), %rax
	cmpq	%rax, %rdx
	setb	%al
.L2144:
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZTVSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE
	.section	.rdata$_ZTVSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE,"dr"
	.linkonce same_size
	.align 8
_ZTVSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE:
	.quad	0
	.quad	_ZTISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE
	.quad	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.quad	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED0Ev
	.quad	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_disposeEv
	.quad	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv
	.quad	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE14_M_get_deleterERKSt9type_info
	.globl	_ZTVSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE
	.section	.rdata$_ZTVSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE,"dr"
	.linkonce same_size
	.align 8
_ZTVSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE:
	.quad	0
	.quad	_ZTISt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE
	.quad	0
	.quad	0
	.quad	__cxa_pure_virtual
	.quad	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv
	.quad	__cxa_pure_virtual
	.globl	_ZTISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE
	.section	.rdata$_ZTISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE,"dr"
	.linkonce same_size
	.align 8
_ZTISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE:
	.quad	_ZTVN10__cxxabiv120__si_class_type_infoE+16
	.quad	_ZTSSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE
	.quad	_ZTISt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE
	.globl	_ZTSSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE
	.section	.rdata$_ZTSSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE,"dr"
	.linkonce same_size
	.align 32
_ZTSSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE:
	.ascii "St23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE\0"
	.section .rdata,"dr"
	.align 32
_ZTSZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_:
	.ascii "*ZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_\0"
	.align 8
_ZTIZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_:
	.quad	_ZTVN10__cxxabiv117__class_type_infoE+16
	.quad	_ZTSZZZ4mainENKUlvE1_clEvENKUlvE_clEvEUlvE1_
	.align 32
_ZTSZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_:
	.ascii "*ZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_\0"
	.align 8
_ZTIZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_:
	.quad	_ZTVN10__cxxabiv117__class_type_infoE+16
	.quad	_ZTSZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE1_clEvEUlvE_
	.align 32
_ZTSZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_:
	.ascii "*ZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_\0"
	.align 8
_ZTIZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_:
	.quad	_ZTVN10__cxxabiv117__class_type_infoE+16
	.quad	_ZTSZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbEUlvE_
	.align 32
_ZTSZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_:
	.ascii "*ZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_\0"
	.align 8
_ZTIZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_:
	.quad	_ZTVN10__cxxabiv117__class_type_infoE+16
	.quad	_ZTSZZZZZZ4mainENKUlvE1_clEvENKUlvE_clEvENKUlvE0_clEvENKUlbE_clEbENKUlvE_clEvEUlvE_
	.globl	_ZTISt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE
	.section	.rdata$_ZTISt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE,"dr"
	.linkonce same_size
	.align 8
_ZTISt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE:
	.quad	_ZTVN10__cxxabiv120__si_class_type_infoE+16
	.quad	_ZTSSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE
	.quad	_ZTISt11_Mutex_baseILN9__gnu_cxx12_Lock_policyE2EE
	.globl	_ZTSSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE
	.section	.rdata$_ZTSSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE,"dr"
	.linkonce same_size
	.align 32
_ZTSSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE:
	.ascii "St16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE\0"
	.section .rdata,"dr"
_ZN9QtPrivate13IsFloatType_vIhEE:
	.space 1
_ZN9QtPrivate16IsIntegralType_vIhEE:
	.byte	1
_ZN9QtPrivate13IsFloatType_vIDsEE:
	.space 1
_ZN9QtPrivate16IsIntegralType_vIDsEE:
	.byte	1
_ZN9QtPrivate13IsFloatType_vIiEE:
	.space 1
_ZN9QtPrivate16IsIntegralType_vIiEE:
	.byte	1
_ZN9QtPrivate16IsIntegralType_vIDF16_EE:
	.space 1
_ZN9QtPrivate13IsFloatType_vIeEE:
	.byte	1
_ZN9QtPrivate16IsIntegralType_vIeEE:
	.space 1
_ZN9QtPrivate13IsFloatType_vIdEE:
	.byte	1
_ZN9QtPrivate16IsIntegralType_vIdEE:
	.space 1
_ZN9QtPrivate13IsFloatType_vIfEE:
	.byte	1
_ZN9QtPrivate16IsIntegralType_vIfEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vI5QCharEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vI20QBasicUtf8StringViewILb0EEEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vI11QStringViewEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vISt9nullopt_tEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vIPKcEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vIcEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vIPFR11QTextStreamS2_EEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vI6QFlagsIN2Qt16KeyboardModifierEEEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vIN2Qt3KeyEEE:
	.space 1
_ZN9QtPrivate13IsFloatType_vIjEE:
	.space 1
_ZN9QtPrivate16IsIntegralType_vIjEE:
	.byte	1
_ZN9QtPrivate13IsFloatType_vIxEE:
	.space 1
_ZN9QtPrivate16IsIntegralType_vIxEE:
	.byte	1
_ZN9QtPrivate13IsFloatType_vItEE:
	.space 1
_ZN9QtPrivate16IsIntegralType_vItEE:
	.byte	1
_ZN9QtPrivate13IsFloatType_vIyEE:
	.space 1
_ZN9QtPrivate16IsIntegralType_vIyEE:
	.byte	1
_ZN9QtPrivate13IsFloatType_vIN2Qt23totally_ordered_wrapperIPK18QAbstractItemModelEEEE:
	.space 1
_ZN9QtPrivate16IsIntegralType_vIN2Qt23totally_ordered_wrapperIPK18QAbstractItemModelEEEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vI5QListI7QStringEEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vI7QStringEE:
	.space 1
_ZNSt8__detail30__integer_to_chars_is_unsignedIjEE:
	.byte	1
_ZNSt8__detail30__integer_to_chars_is_unsignedImEE:
	.byte	1
_ZNSt8__detail30__integer_to_chars_is_unsignedIyEE:
	.byte	1
_ZN9QtPrivate38is_standard_or_extended_integer_type_vIiEE:
	.byte	1
_ZN9QtPrivate38is_standard_or_extended_integer_type_vIxEE:
	.byte	1
_ZN17QtOrderingPrivate18is_ordering_type_vI14ForumLobbyRoomEE:
	.space 1
_ZN9QtPrivate14IsUnsignedEnumI14ForumLobbyRoomLb0EEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vIN10PublishKit12ResourceKindEEE:
	.space 1
_ZN9QtPrivate14IsUnsignedEnumIN10PublishKit12ResourceKindELb1EEE:
	.space 1
_ZN17QtOrderingPrivate18is_ordering_type_vI8QVariantEE:
	.space 1
_ZN9QtPrivate14IsUnsignedEnumI8QVariantLb0EEE:
	.space 1
	.section	.text$_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.def	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED1Ev
_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED1Ev:
.LFB33133:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	leaq	16+_ZTVSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE(%rip), %rdx
	movq	16(%rbp), %rax
	movq	%rdx, (%rax)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EED2Ev
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED0Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED0Ev
	.def	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED0Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED0Ev
_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED0Ev:
.LFB33134:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED1Ev
	movq	16(%rbp), %rax
	movl	$24, %edx
	movq	%rax, %rcx
	call	_ZdlPvy
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_disposeEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_disposeEv
	.def	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_disposeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_disposeEv
_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_disposeEv:
.LFB33135:
	pushq	%rbp
	.seh_pushreg	%rbp
	pushq	%rbx
	.seh_pushreg	%rbx
	subq	$56, %rsp
	.seh_stackalloc	56
	leaq	48(%rsp), %rbp
	.seh_setframe	%rbp, 48
	.seh_endprologue
	movq	%rcx, 32(%rbp)
	movq	32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE6_M_ptrEv
	movq	%rax, %rbx
	movq	32(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_Impl8_M_allocEv
	movq	%rax, -8(%rbp)
	movq	%rbx, -16(%rbp)
	movq	-16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZSt8_DestroyIbEvPT_
	nop
	nop
	addq	$56, %rsp
	popq	%rbx
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv
	.def	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv
_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE10_M_destroyEv:
.LFB33136:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$80, %rsp
	.seh_stackalloc	80
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	addq	$16, %rax
	movq	%rax, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_Impl8_M_allocEv
	movq	%rax, -8(%rbp)
	leaq	-17(%rbp), %rax
	movq	%rax, -16(%rbp)
	nop
	nop
	movq	16(%rbp), %rcx
	leaq	-17(%rbp), %rdx
	leaq	-48(%rbp), %rax
	movq	%rcx, %r8
	movq	%rax, %rcx
	call	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEEC1ERS5_PS4_
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EED1Ev
	leaq	-48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt15__allocated_ptrISaISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEEED1Ev
	leaq	-17(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt15__new_allocatorISt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EEED2Ev
	nop
	nop
	addq	$80, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE14_M_get_deleterERKSt9type_info,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE14_M_get_deleterERKSt9type_info
	.def	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE14_M_get_deleterERKSt9type_info;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE14_M_get_deleterERKSt9type_info
_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE14_M_get_deleterERKSt9type_info:
.LFB33137:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$48, %rsp
	.seh_stackalloc	48
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE6_M_ptrEv
	movq	%rax, -8(%rbp)
	call	_ZNSt19_Sp_make_shared_tag5_S_tiEv
	cmpq	%rax, 24(%rbp)
	je	.L2150
	movq	24(%rbp), %rax
	leaq	_ZTISt19_Sp_make_shared_tag(%rip), %rdx
	movq	%rax, %rcx
	call	_ZNKSt9type_infoeqERKS_
	testb	%al, %al
	je	.L2151
.L2150:
	movl	$1, %eax
	jmp	.L2152
.L2151:
	movl	$0, %eax
.L2152:
	testb	%al, %al
	je	.L2153
	movq	-8(%rbp), %rax
	jmp	.L2154
.L2153:
	movl	$0, %eax
.L2154:
	addq	$48, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_Impl8_M_allocEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_Impl8_M_allocEv
	.def	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_Impl8_M_allocEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_Impl8_M_allocEv
_ZNSt23_Sp_counted_ptr_inplaceIbSaIvELN9__gnu_cxx12_Lock_policyE2EE5_Impl8_M_allocEv:
.LFB33152:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$32, %rsp
	.seh_stackalloc	32
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EE6_S_getERS1_
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EE6_S_getERS1_,"x"
	.linkonce discard
	.globl	_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EE6_S_getERS1_
	.def	_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EE6_S_getERS1_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EE6_S_getERS1_
_ZNSt14_Sp_ebo_helperILi0ESaIvELb1EE6_S_getERS1_:
.LFB33158:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	16(%rbp), %rax
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt8_DestroyIbEvPT_,"x"
	.linkonce discard
	.globl	_ZSt8_DestroyIbEvPT_
	.def	_ZSt8_DestroyIbEvPT_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8_DestroyIbEvPT_
_ZSt8_DestroyIbEvPT_:
.LFB33159:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	nop
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZTISt19_Sp_make_shared_tag
	.section	.rdata$_ZTISt19_Sp_make_shared_tag,"dr"
	.linkonce same_size
	.align 8
_ZTISt19_Sp_make_shared_tag:
	.quad	_ZTVN10__cxxabiv117__class_type_infoE+16
	.quad	_ZTSSt19_Sp_make_shared_tag
	.globl	_ZTSSt19_Sp_make_shared_tag
	.section	.rdata$_ZTSSt19_Sp_make_shared_tag,"dr"
	.linkonce same_size
	.align 16
_ZTSSt19_Sp_make_shared_tag:
	.ascii "St19_Sp_make_shared_tag\0"
	.globl	_ZTISt11_Mutex_baseILN9__gnu_cxx12_Lock_policyE2EE
	.section	.rdata$_ZTISt11_Mutex_baseILN9__gnu_cxx12_Lock_policyE2EE,"dr"
	.linkonce same_size
	.align 8
_ZTISt11_Mutex_baseILN9__gnu_cxx12_Lock_policyE2EE:
	.quad	_ZTVN10__cxxabiv117__class_type_infoE+16
	.quad	_ZTSSt11_Mutex_baseILN9__gnu_cxx12_Lock_policyE2EE
	.globl	_ZTSSt11_Mutex_baseILN9__gnu_cxx12_Lock_policyE2EE
	.section	.rdata$_ZTSSt11_Mutex_baseILN9__gnu_cxx12_Lock_policyE2EE,"dr"
	.linkonce same_size
	.align 32
_ZTSSt11_Mutex_baseILN9__gnu_cxx12_Lock_policyE2EE:
	.ascii "St11_Mutex_baseILN9__gnu_cxx12_Lock_policyE2EE\0"
	.weak	__cxa_pure_virtual
	.ident	"GCC: (x86_64-posix-seh-rev1, Built by MinGW-Builds project) 13.1.0"
	.def	memchr;	.scl	2;	.type	32;	.endef
	.def	memchr;	.scl	2;	.type	32;	.endef
	.def	memcpy;	.scl	2;	.type	32;	.endef
	.def	_Unwind_Resume;	.scl	2;	.type	32;	.endef
	.def	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEEC1Ev;	.scl	2;	.type	32;	.endef
	.def	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEE6resizeEy;	.scl	2;	.type	32;	.endef
	.def	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEE4dataEv;	.scl	2;	.type	32;	.endef
	.def	_ZNSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEED1Ev;	.scl	2;	.type	32;	.endef
	.def	_ZNKSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEE4sizeEv;	.scl	2;	.type	32;	.endef
	.def	_ZNKSt7__cxx1112basic_stringIwSt11char_traitsIwESaIwEE5c_strEv;	.scl	2;	.type	32;	.endef
	.def	_ZN15SettingsManager8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZNK15SettingsManager11getPropertyERK7QStringRK8QVariant;	.scl	2;	.type	32;	.endef
	.def	_ZN15SettingsManager11setPropertyERK7QStringRK8QVariant;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBoxC1EP7QWidget;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox14setWindowTitleERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox7setIconENS_4IconE;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox7setTextERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox22setInformativeMarkdownERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox17setCardWidthRangeEii;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox25setInfoBrowserHeightRangeEii;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox23setInfoBrowserFullWidthEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox11setCheckBoxERK7QStringb;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox18setStandardButtonsE6QFlagsINS_14StandardButtonEE;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox13setButtonTextENS_14StandardButtonERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox4execEv;	.scl	2;	.type	32;	.endef
	.def	_ZNK13AppMessageBox17isCheckBoxCheckedEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBoxD1Ev;	.scl	2;	.type	32;	.endef
	.def	_ZN16AnnouncementFeed8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZN16AnnouncementFeed7refreshEb;	.scl	2;	.type	32;	.endef
	.def	_ZN13UpdateChecker8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13UpdateChecker15checkForUpdatesEP7QWidgetb;	.scl	2;	.type	32;	.endef
	.def	_ZN13AndroidBridge16isAndroidRuntimeEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13AndroidBridge17hasAllFilesAccessEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13AppMessageBox8questionEP7QWidgetRK7QStringS4_6QFlagsINS_14StandardButtonEES6_;	.scl	2;	.type	32;	.endef
	.def	_ZN13AndroidBridge20ensureAllFilesAccessEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13AndroidBridge26hasLegacyStoragePermissionEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13AndroidBridge31requestLegacyStoragePermissionsEv;	.scl	2;	.type	32;	.endef
	.def	__cxa_guard_acquire;	.scl	2;	.type	32;	.endef
	.def	atexit;	.scl	2;	.type	32;	.endef
	.def	__cxa_guard_release;	.scl	2;	.type	32;	.endef
	.def	__cxa_guard_abort;	.scl	2;	.type	32;	.endef
	.def	_ZN13CrashReporter8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13CrashReporter11setAppPhaseERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN9Telemetry8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZN9Telemetry8shutdownEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13CrashReporter8shutdownEv;	.scl	2;	.type	32;	.endef
	.def	_ZN14LauncherLogger8shutdownEv;	.scl	2;	.type	32;	.endef
	.def	_ZN10MainWindow12showFromTrayEv;	.scl	2;	.type	32;	.endef
	.def	_ZN10MainWindow29handleExternalQuickLaunchFileERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN10MainWindow21handleExternalJoinUrlERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN13CrashReporter21processPendingReportsEP7QWidgetSt8functionIFvvEE;	.scl	2;	.type	32;	.endef
	.def	_ZN10MainWindow18showOnboardingPageEb;	.scl	2;	.type	32;	.endef
	.def	_ZN21StartupProgressWidget11hideStartupEv;	.scl	2;	.type	32;	.endef
	.def	_ZN18PerformanceMonitor8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZN18PerformanceMonitor14endMeasurementERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN9Telemetry5startEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13CrashReporter14setCurrentPageERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN9Telemetry8pageViewERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN21StartupProgressWidget14updateProgressEiRK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN18QuickLaunchManager23registerFileAssociationEP7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN14LauncherLogger7installEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13CrashReporter7installEv;	.scl	2;	.type	32;	.endef
	.def	_ZN9Telemetry7installEv;	.scl	2;	.type	32;	.endef
	.def	_ZN13LowConfigMode8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZN21StartupProgressWidget8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZNK13LowConfigMode20areAnimationsEnabledEv;	.scl	2;	.type	32;	.endef
	.def	_ZN21StartupProgressWidget20setAnimationsEnabledEb;	.scl	2;	.type	32;	.endef
	.def	_ZN21StartupProgressWidget11showStartupEv;	.scl	2;	.type	32;	.endef
	.def	_ZN21StartupProgressWidget10applyThemeEv;	.scl	2;	.type	32;	.endef
	.def	_ZN18PerformanceMonitor16startMeasurementERK7QString;	.scl	2;	.type	32;	.endef
	.def	_ZN8Platform16getDataDirectoryEv;	.scl	2;	.type	32;	.endef
	.def	_ZN15LanguageManager8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZN15LanguageManager16loadLanguageSyncEv;	.scl	2;	.type	32;	.endef
	.def	_ZN10MainWindowC1EP7QWidget;	.scl	2;	.type	32;	.endef
	.def	_Znwy;	.scl	2;	.type	32;	.endef
	.def	_ZN19ContentFavoriteSync8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZN12GameLauncher8instanceEv;	.scl	2;	.type	32;	.endef
	.def	_ZN12GameLauncher13initJavaCacheEv;	.scl	2;	.type	32;	.endef
	.def	_ZN16AsyncInitializerC1EP7QObject;	.scl	2;	.type	32;	.endef
	.def	_ZN16AsyncInitializer24startAsyncInitializationEv;	.scl	2;	.type	32;	.endef
	.def	_ZN10MainWindowD1Ev;	.scl	2;	.type	32;	.endef
	.def	_ZdlPvy;	.scl	2;	.type	32;	.endef
	.def	_ZSt25__throw_bad_function_callv;	.scl	2;	.type	32;	.endef
	.def	memmove;	.scl	2;	.type	32;	.endef
	.def	_ZSt28__throw_bad_array_new_lengthv;	.scl	2;	.type	32;	.endef
	.def	_ZSt17__throw_bad_allocv;	.scl	2;	.type	32;	.endef
	.def	__cxa_pure_virtual;	.scl	2;	.type	32;	.endef
	.def	_ZNKSt9type_infoeqERKS_;	.scl	2;	.type	32;	.endef
	.section	.rdata$.refptr._ZN16AsyncInitializer16staticMetaObjectE, "dr"
	.globl	.refptr._ZN16AsyncInitializer16staticMetaObjectE
	.linkonce	discard
.refptr._ZN16AsyncInitializer16staticMetaObjectE:
	.quad	_ZN16AsyncInitializer16staticMetaObjectE
	.section	.rdata$.refptr._ZN10MainWindow16staticMetaObjectE, "dr"
	.globl	.refptr._ZN10MainWindow16staticMetaObjectE
	.linkonce	discard
.refptr._ZN10MainWindow16staticMetaObjectE:
	.quad	_ZN10MainWindow16staticMetaObjectE
	.section	.rdata$.refptr._ZN16AnnouncementFeed16staticMetaObjectE, "dr"
	.globl	.refptr._ZN16AnnouncementFeed16staticMetaObjectE
	.linkonce	discard
.refptr._ZN16AnnouncementFeed16staticMetaObjectE:
	.quad	_ZN16AnnouncementFeed16staticMetaObjectE
	.section	.rdata$.refptr._ZN16AsyncInitializer25allInitializationFinishedEv, "dr"
	.globl	.refptr._ZN16AsyncInitializer25allInitializationFinishedEv
	.linkonce	discard
.refptr._ZN16AsyncInitializer25allInitializationFinishedEv:
	.quad	_ZN16AsyncInitializer25allInitializationFinishedEv
	.section	.rdata$.refptr._ZN10MainWindow18onboardingFinishedEb, "dr"
	.globl	.refptr._ZN10MainWindow18onboardingFinishedEb
	.linkonce	discard
.refptr._ZN10MainWindow18onboardingFinishedEb:
	.quad	_ZN10MainWindow18onboardingFinishedEb
	.section	.rdata$.refptr._ZTV16AsyncInitializer, "dr"
	.globl	.refptr._ZTV16AsyncInitializer
	.linkonce	discard
.refptr._ZTV16AsyncInitializer:
	.quad	_ZTV16AsyncInitializer
	.section	.rdata$.refptr._ZN16AnnouncementFeed14loadingChangedEb, "dr"
	.globl	.refptr._ZN16AnnouncementFeed14loadingChangedEb
	.linkonce	discard
.refptr._ZN16AnnouncementFeed14loadingChangedEb:
	.quad	_ZN16AnnouncementFeed14loadingChangedEb
