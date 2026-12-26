@ unprot_019: recovered from the wood rpg 1.62 binary. Raw words with an ARM
@ disassembly for reference (thumb parts and data show as nonsense or .word).
	.arm
	.word	0xe5802004	@ 0: str r2, [r0, #4]
	.word	0xe5802000	@ 4: str r2, [r0]
	.word	0xe58de004	@ 8: str lr, [sp, #4]
	.word	0xe92d003f	@ c: push {r0, r1, r2, r3, r4, r5}
	.word	0xe1a01005	@ 10: mov r1, r5
	.word	0xe2410010	@ 14: sub r0, r1, #16
	.word	0xe28f2090	@ 18: add r2, pc, #144
	.word	0xe28f300c	@ 1c: add r3, pc, #12
	.word	0xe3a04008	@ 20: mov r4, #8
	.word	0xe3a054eb	@ 24: mov r5, #-352321536
	.word	0xeb00000a	@ 28: bl 0x58
	.word	0xe8bdc03f	@ 2c: pop {r0, r1, r2, r3, r4, r5, lr, pc}
	.word	0xe3a00000	@ 30: mov r0, #0
	.word	0xe92d41ff	@ 34: push {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
	.word	0xe1a00005	@ 38: mov r0, r5
	.word	0xe080100b	@ 3c: add r1, r0, fp
	.word	0xe28f2074	@ 40: add r2, pc, #116
	.word	0xe28f3034	@ 44: add r3, pc, #52
	.word	0xe3a04004	@ 48: mov r4, #4
	.word	0xe3a054eb	@ 4c: mov r5, #-352321536
	.word	0xeb000000	@ 50: bl 0x58
	.word	0xe8bd81ff	@ 54: pop {r0, r1, r2, r3, r4, r5, r6, r7, r8, pc}
	.word	0xe92d41ff	@ 58: push {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
	.word	0xfa000019	@ 5c: blx 0xc8
	.word	0xe3500000	@ 60: cmp r0, #0
	.word	0x0afffffa	@ 64: beq 0x54
	.word	0xe0406004	@ 68: sub r6, r0, r4
	.word	0xfb00001c	@ 6c: blx 0xe6
	.word	0xe1877005	@ 70: orr r7, r7, r5
	.word	0xe5867000	@ 74: str r7, [r6]
	.word	0xee076f3e	@ 78: mcr 15, 0, r6, cr7, cr14, {1}
	.word	0xeafffff6	@ 7c: b 0x5c
	.word	0xe92d500f	@ 80: push {r0, r1, r2, r3, ip, lr}
	.word	0xe1a01004	@ 84: mov r1, r4
	.word	0xe3510902	@ 88: cmp r1, #32768
	.word	0x33a01902	@ 8c: movcc r1, #32768
	.word	0xefc0def3	@ 90: svc 0x00c0def3
	.word	0xefc0def4	@ 94: svc 0x00c0def4
	.word	0xefc0def5	@ 98: svc 0x00c0def5
	.word	0xe59f2008	@ 9c: ldr r2, [pc, #8]
	.word	0xe12fff32	@ a0: blx r2
	.word	0xe3a0e000	@ a4: mov lr, #0
	.word	0xe8bd900f	@ a8: pop {r0, r1, r2, r3, ip, pc}
	.word	0xefc0def1	@ ac: svc 0x00c0def1
	.word	0x3affffae	@ b0: bcc 0xffffff70
	.word	0xe3a00000	@ b4: mov r0, #0
	.word	0xe28dd008	@ b8: add sp, sp, #8
	.word	0xe5c101ad	@ bc: strb r0, [r1, #429]
	.word	0xe5c101ae	@ c0: strb r0, [r1, #430]
	.word	0xe5c101af	@ c4: strb r0, [r1, #431]
	.word	0xca1cb5fc	@ c8: bgt 0x72d8c0
	.word	0xd2084288	@ cc: andle r4, r8, #136, 4
	.word	0x42aac8e0	@ d0: adcmi ip, sl, #224, 16
	.word	0x42b3d103	@ d4: adcsmi sp, r3, #-1073741824
	.word	0x42bcd101	@ d8: adcsmi sp, ip, #1073741824
	.word	0x3808d002	@ dc: stmdacc r8, {r1, ip, lr, pc}
	.word	0x2000e7f4	@ e0: strdcs lr, [r0], -r4
	.word	0x1b9fbdfc	@ e4: blne 0xfe7ef8dc
	.word	0x01bf3f08	@ e8: @ <UNDEFINED> instruction: 0x01bf3f08
	.word	0x47700a3f	@ ec: @ <UNDEFINED> instruction: 0x47700a3f
.end
