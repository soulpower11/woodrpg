	.arch	armv4t
	.cpu	arm7tdmi
	.text
	.align	2
	.global swiSoftReset_0
	.thumb_func
	.type	swiSoftReset_0, %function
swiSoftReset_0:
	swi	0x00
	.end
