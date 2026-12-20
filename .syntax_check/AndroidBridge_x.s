	.file	"AndroidBridge.cpp"
	.text
	.section .rdata,"dr"
	.align 8
_ZL30QVarLengthArrayDefaultPrealloc:
	.quad	256
	.align 8
_ZN9QtPrivateL12MaxAllocSizeE:
	.quad	9223372036854775807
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
	.section	.text$_ZN10QArrayData5derefEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN10QArrayData5derefEv
	.def	_ZN10QArrayData5derefEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QArrayData5derefEv
_ZN10QArrayData5derefEv:
.LFB4461:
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
	.section .rdata,"dr"
	.align 8
_ZN9QtPrivateL21MaxPrimitiveAlignmentE:
	.quad	16
	.section	.text$_ZN7QStringaSEOS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QStringaSEOS_
	.def	_ZN7QStringaSEOS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QStringaSEOS_
_ZN7QStringaSEOS_:
.LFB7062:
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
	call	_ZN7QString4swapERS_
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZN7QString4swapERS_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QString4swapERS_
	.def	_ZN7QString4swapERS_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QString4swapERS_
_ZN7QString4swapERS_:
.LFB7063:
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
	call	_ZN17QArrayDataPointerIDsE4swapERS0_
	nop
	addq	$32, %rsp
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
.LFB7378:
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
	.section	.text$_ZN7QStringC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN7QStringC1Ev
	.def	_ZN7QStringC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN7QStringC1Ev
_ZN7QStringC1Ev:
.LFB7441:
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
.LFB7444:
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
	.text
	.globl	_ZN13AndroidBridge16isAndroidRuntimeEv
	.def	_ZN13AndroidBridge16isAndroidRuntimeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge16isAndroidRuntimeEv
_ZN13AndroidBridge16isAndroidRuntimeEv:
.LFB7662:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge18applyImmersiveModeEv
	.def	_ZN13AndroidBridge18applyImmersiveModeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge18applyImmersiveModeEv
_ZN13AndroidBridge18applyImmersiveModeEv:
.LFB7663:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge15systemBarsStateEv
	.def	_ZN13AndroidBridge15systemBarsStateEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge15systemBarsStateEv
_ZN13AndroidBridge15systemBarsStateEv:
.LFB7664:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge20installImmersiveModeEv
	.def	_ZN13AndroidBridge20installImmersiveModeEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge20installImmersiveModeEv
_ZN13AndroidBridge20installImmersiveModeEv:
.LFB7665:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	nop
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge17hasAllFilesAccessEv
	.def	_ZN13AndroidBridge17hasAllFilesAccessEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge17hasAllFilesAccessEv
_ZN13AndroidBridge17hasAllFilesAccessEv:
.LFB7666:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge20ensureAllFilesAccessEv
	.def	_ZN13AndroidBridge20ensureAllFilesAccessEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge20ensureAllFilesAccessEv
_ZN13AndroidBridge20ensureAllFilesAccessEv:
.LFB7667:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge26hasLegacyStoragePermissionEv
	.def	_ZN13AndroidBridge26hasLegacyStoragePermissionEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge26hasLegacyStoragePermissionEv
_ZN13AndroidBridge26hasLegacyStoragePermissionEv:
.LFB7668:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$1, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge31requestLegacyStoragePermissionsEv
	.def	_ZN13AndroidBridge31requestLegacyStoragePermissionsEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge31requestLegacyStoragePermissionsEv
_ZN13AndroidBridge31requestLegacyStoragePermissionsEv:
.LFB7669:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge9launchAppERK7QString
	.def	_ZN13AndroidBridge9launchAppERK7QString;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge9launchAppERK7QString
_ZN13AndroidBridge9launchAppERK7QString:
.LFB7670:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge13launchBedrockEv
	.def	_ZN13AndroidBridge13launchBedrockEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge13launchBedrockEv
_ZN13AndroidBridge13launchBedrockEv:
.LFB7671:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge10installApkERK7QString
	.def	_ZN13AndroidBridge10installApkERK7QString;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge10installApkERK7QString
_ZN13AndroidBridge10installApkERK7QString:
.LFB7672:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge9shareFileERK7QStringS2_
	.def	_ZN13AndroidBridge9shareFileERK7QStringS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge9shareFileERK7QStringS2_
_ZN13AndroidBridge9shareFileERK7QStringS2_:
.LFB7673:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge14isAppInstalledERK7QString
	.def	_ZN13AndroidBridge14isAppInstalledERK7QString;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge14isAppInstalledERK7QString
_ZN13AndroidBridge14isAppInstalledERK7QString:
.LFB7674:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge12openPathWithERK7QStringS2_S2_
	.def	_ZN13AndroidBridge12openPathWithERK7QStringS2_S2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge12openPathWithERK7QStringS2_S2_
_ZN13AndroidBridge12openPathWithERK7QStringS2_S2_:
.LFB7675:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movl	$0, %eax
	popq	%rbp
	ret
	.seh_endproc
	.section .rdata,"dr"
	.align 8
.LC0:
	.ascii "Lhb\227\353_wc/T\250R(WS_MRs^\360Sp\215 \0.\0b\0l\0o\0c\0k\0b\0o\0x\0 \0\207e\366N\14\377\340e\0\227\372V\232[\353_wc\271e\17_\0\0"
	.text
	.globl	_ZN13AndroidBridge25requestHomeScreenShortcutERK7QStringS2_S2_RK7QPixmapPS0_
	.def	_ZN13AndroidBridge25requestHomeScreenShortcutERK7QStringS2_S2_RK7QPixmapPS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge25requestHomeScreenShortcutERK7QStringS2_S2_RK7QPixmapPS0_
_ZN13AndroidBridge25requestHomeScreenShortcutERK7QStringS2_S2_RK7QPixmapPS0_:
.LFB7676:
	pushq	%rbp
	.seh_pushreg	%rbp
	movq	%rsp, %rbp
	.seh_setframe	%rbp, 0
	subq	$96, %rsp
	.seh_stackalloc	96
	.seh_endprologue
	movq	%rcx, 16(%rbp)
	movq	%rdx, 24(%rbp)
	movq	%r8, 32(%rbp)
	movq	%r9, 40(%rbp)
	cmpq	$0, 48(%rbp)
	je	.L37
	leaq	-32(%rbp), %rax
	leaq	.LC0(%rip), %rdx
	movq	%rdx, -8(%rbp)
	movq	-8(%rbp), %rdx
	movl	$34, %r9d
	movq	%rdx, %r8
	movl	$0, %edx
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	leaq	-32(%rbp), %rdx
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringC1EO17QArrayDataPointerIDsE
	leaq	-64(%rbp), %rdx
	movq	48(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringaSEOS_
	leaq	-64(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN7QStringD1Ev
	leaq	-32(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsED1Ev
.L37:
	movl	$0, %eax
	addq	$96, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge29takePendingQuickLaunchPayloadEv
	.def	_ZN13AndroidBridge29takePendingQuickLaunchPayloadEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge29takePendingQuickLaunchPayloadEv
_ZN13AndroidBridge29takePendingQuickLaunchPayloadEv:
.LFB7677:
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
	call	_ZN7QStringC1Ev
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge28setQuickLaunchPayloadHandlerESt8functionIFvRK7QStringEE
	.def	_ZN13AndroidBridge28setQuickLaunchPayloadHandlerESt8functionIFvRK7QStringEE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge28setQuickLaunchPayloadHandlerESt8functionIFvRK7QStringEE
_ZN13AndroidBridge28setQuickLaunchPayloadHandlerESt8functionIFvRK7QStringEE:
.LFB7678:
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
	.globl	_ZN13AndroidBridge22takePendingExternalUrlEv
	.def	_ZN13AndroidBridge22takePendingExternalUrlEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge22takePendingExternalUrlEv
_ZN13AndroidBridge22takePendingExternalUrlEv:
.LFB7679:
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
	call	_ZN7QStringC1Ev
	movq	16(%rbp), %rax
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.globl	_ZN13AndroidBridge21setExternalUrlHandlerESt8functionIFvRK7QStringEE
	.def	_ZN13AndroidBridge21setExternalUrlHandlerESt8functionIFvRK7QStringEE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN13AndroidBridge21setExternalUrlHandlerESt8functionIFvRK7QStringEE
_ZN13AndroidBridge21setExternalUrlHandlerESt8functionIFvRK7QStringEE:
.LFB7680:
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
	.section	.text$_ZN19QBasicAtomicIntegerIiE5derefEv,"x"
	.linkonce discard
	.align 2
	.globl	_ZN19QBasicAtomicIntegerIiE5derefEv
	.def	_ZN19QBasicAtomicIntegerIiE5derefEv;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN19QBasicAtomicIntegerIiE5derefEv
_ZN19QBasicAtomicIntegerIiE5derefEv:
.LFB7837:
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
	.section	.text$_ZN17QArrayDataPointerIDsE4swapERS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsE4swapERS0_
	.def	_ZN17QArrayDataPointerIDsE4swapERS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsE4swapERS0_
_ZN17QArrayDataPointerIDsE4swapERS0_:
.LFB8496:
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
	call	_Z11qt_ptr_swapI15QTypedArrayDataIDsEEvRPT_S4_
	movq	24(%rbp), %rax
	leaq	8(%rax), %rdx
	movq	16(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rcx
	call	_Z11qt_ptr_swapIDsEvRPT_S2_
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
	.section	.text$_ZN17QArrayDataPointerIDsEC1EOS0_,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsEC1EOS0_
	.def	_ZN17QArrayDataPointerIDsEC1EOS0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsEC1EOS0_
_ZN17QArrayDataPointerIDsEC1EOS0_:
.LFB8506:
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
.LFB8509:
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
	je	.L52
	movq	16(%rbp), %rax
	movq	%rax, %rcx
	call	_ZN17QArrayDataPointerIDsEptEv
	movq	%rax, %rcx
	call	_ZN9QtPrivate12QPodArrayOpsIDsE10destroyAllEv
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN15QTypedArrayDataIDsE10deallocateEP10QArrayData
.L52:
	nop
	addq	$32, %rsp
	popq	%rbp
	ret
	.seh_endproc
	.section	.text$_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_,"x"
	.linkonce discard
	.globl	_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_
	.def	_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_
_ZSt4moveIR17QArrayDataPointerIDsEEONSt16remove_referenceIT_E4typeEOS4_:
.LFB8534:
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
	.section	.text$_ZN17QArrayDataPointerIDsEC1Ev,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsEC1Ev
	.def	_ZN17QArrayDataPointerIDsEC1Ev;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsEC1Ev
_ZN17QArrayDataPointerIDsEC1Ev:
.LFB8551:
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
	.section	.text$_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx,"x"
	.linkonce discard
	.align 2
	.globl	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
	.def	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx
_ZN17QArrayDataPointerIDsEC1EP15QTypedArrayDataIDsEPDsx:
.LFB8593:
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
	.section	.text$_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE
	.def	_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE
_ZSt7forwardIiEOT_RNSt16remove_referenceIS0_E4typeE:
.LFB8665:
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
	.section	.text$_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E,"x"
	.linkonce discard
	.globl	_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E
	.def	_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E
_ZN10QAtomicOpsIiE5derefIiEEbRSt6atomicIT_E:
.LFB8671:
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
	.section	.text$_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_,"x"
	.linkonce discard
	.globl	_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_
	.def	_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_
_ZSt4swapIxENSt9enable_ifIXsrSt6__and_IJSt6__not_ISt15__is_tuple_likeIT_EESt21is_move_constructibleIS4_ESt18is_move_assignableIS4_EEE5valueEvE4typeERS4_SE_:
.LFB8865:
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
	.section	.text$_ZSt8exchangeIxiET_RS0_OT0_,"x"
	.linkonce discard
	.globl	_ZSt8exchangeIxiET_RS0_OT0_
	.def	_ZSt8exchangeIxiET_RS0_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8exchangeIxiET_RS0_OT0_
_ZSt8exchangeIxiET_RS0_OT0_:
.LFB8868:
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
	.section	.text$_Z11qt_ptr_swapI15QTypedArrayDataIDsEEvRPT_S4_,"x"
	.linkonce discard
	.globl	_Z11qt_ptr_swapI15QTypedArrayDataIDsEEvRPT_S4_
	.def	_Z11qt_ptr_swapI15QTypedArrayDataIDsEEvRPT_S4_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z11qt_ptr_swapI15QTypedArrayDataIDsEEvRPT_S4_
_Z11qt_ptr_swapI15QTypedArrayDataIDsEEvRPT_S4_:
.LFB8889:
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
	.section	.text$_Z11qt_ptr_swapIDsEvRPT_S2_,"x"
	.linkonce discard
	.globl	_Z11qt_ptr_swapIDsEvRPT_S2_
	.def	_Z11qt_ptr_swapIDsEvRPT_S2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_Z11qt_ptr_swapIDsEvRPT_S2_
_Z11qt_ptr_swapIDsEvRPT_S2_:
.LFB8890:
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
	.section	.text$_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_,"x"
	.linkonce discard
	.globl	_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
	.def	_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
_ZSt8exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_:
.LFB8891:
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
.LFB8892:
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
.LFB8893:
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
	je	.L72
	movq	16(%rbp), %rax
	movq	(%rax), %rax
	movq	%rax, %rcx
	call	_ZN10QArrayData5derefEv
	testb	%al, %al
	je	.L73
.L72:
	movl	$1, %eax
	jmp	.L74
.L73:
	movl	$0, %eax
.L74:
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
.LFB8894:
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
.LFB8895:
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
.LFB8896:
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
	.section	.text$_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_
	.def	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_
_ZSt4moveIRxEONSt16remove_referenceIT_E4typeEOS2_:
.LFB9036:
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
	.section	.text$_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE,"x"
	.linkonce discard
	.globl	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
	.def	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE
_ZSt7forwardIDnEOT_RNSt16remove_referenceIS0_E4typeE:
.LFB9037:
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
	.section	.text$_ZSt10__exchangeIxiET_RS0_OT0_,"x"
	.linkonce discard
	.globl	_ZSt10__exchangeIxiET_RS0_OT0_
	.def	_ZSt10__exchangeIxiET_RS0_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt10__exchangeIxiET_RS0_OT0_
_ZSt10__exchangeIxiET_RS0_OT0_:
.LFB9040:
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
	.section	.text$_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_,"x"
	.linkonce discard
	.globl	_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
	.def	_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_
_ZSt10__exchangeIP15QTypedArrayDataIDsEDnET_RS3_OT0_:
.LFB9044:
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
.LFB9045:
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
	.section	.text$_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_,"x"
	.linkonce discard
	.globl	_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_
	.def	_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_;	.scl	2;	.type	32;	.endef
	.seh_proc	_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_
_ZSt4moveIRP15QTypedArrayDataIDsEEONSt16remove_referenceIT_E4typeEOS5_:
.LFB9114:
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
.LFB9115:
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
_ZNSt8__detail30__integer_to_chars_is_unsignedIjEE:
	.byte	1
_ZNSt8__detail30__integer_to_chars_is_unsignedImEE:
	.byte	1
_ZNSt8__detail30__integer_to_chars_is_unsignedIyEE:
	.byte	1
	.ident	"GCC: (x86_64-posix-seh-rev1, Built by MinGW-Builds project) 13.1.0"
