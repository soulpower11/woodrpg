@ plain BIOS soft reset, entry point is taken from the header at 0x02fffe34
	.syntax	unified
	.thumb
	.section .text.woodSoftReset,"ax"
	.global	woodSoftReset
	.type	woodSoftReset, %function
	.thumb_func
woodSoftReset:
	swi	0
	bx	lr
