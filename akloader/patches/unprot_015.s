@ unprot_015: recovered from the wood rpg 1.62 binary. Raw words with an ARM
@ disassembly for reference (thumb parts and data show as nonsense or .word).
	.arm
	.word	0xe1a05000	@ 0: mov r5, r0
	.word	0xe24dd008	@ 4: sub sp, sp, #8
	.word	0xe92d403f	@ 8: push {r0, r1, r2, r3, r4, r5, lr}
	.word	0xe2854004	@ c: add r4, r5, #4
	.word	0xe28d5024	@ 10: add r5, sp, #36
	.word	0xe8950007	@ 14: ldm r5, {r0, r1, r2}
	.word	0xe2455008	@ 18: sub r5, r5, #8
	.word	0xe28f3004	@ 1c: add r3, pc, #4
	.word	0xe885001f	@ 20: stm r5, {r0, r1, r2, r3, r4}
	.word	0xe8bd803f	@ 24: pop {r0, r1, r2, r3, r4, r5, pc}
	.word	0xe8bd0004	@ 28: ldmfd sp!, {r2}
	.word	0xe92d003f	@ 2c: push {r0, r1, r2, r3, r4, r5}
	.word	0xe8920003	@ 30: ldm r2, {r0, r1}
	.word	0xe0801001	@ 34: add r1, r0, r1
	.word	0xe28f20ec	@ 38: add r2, pc, #236
	.word	0xe28f3020	@ 3c: add r3, pc, #32
	.word	0xe3a04004	@ 40: mov r4, #4
	.word	0xe59f5110	@ 44: ldr r5, [pc, #272]
	.word	0xeb00001d	@ 48: bl 0xc4
	.word	0xe28f20e4	@ 4c: add r2, pc, #228
	.word	0xe28f303c	@ 50: add r3, pc, #60
	.word	0xe3a04008	@ 54: mov r4, #8
	.word	0xe3a05000	@ 58: mov r5, #0
	.word	0xeb000018	@ 5c: bl 0xc4
	.word	0xe8bd803f	@ 60: pop {r0, r1, r2, r3, r4, r5, pc}
	.word	0xe5802004	@ 64: str r2, [r0, #4]
	.word	0xe5802000	@ 68: str r2, [r0]
	.word	0xe58de004	@ 6c: str lr, [sp, #4]
	.word	0xe92d003f	@ 70: push {r0, r1, r2, r3, r4, r5}
	.word	0xe1a01005	@ 74: mov r1, r5
	.word	0xe2410010	@ 78: sub r0, r1, #16
	.word	0xe28f20b4	@ 7c: add r2, pc, #180
	.word	0xe28f300c	@ 80: add r3, pc, #12
	.word	0xe3a04008	@ 84: mov r4, #8
	.word	0xe3a05000	@ 88: mov r5, #0
	.word	0xeb00000c	@ 8c: bl 0xc4
	.word	0xe8bdc03f	@ 90: pop {r0, r1, r2, r3, r4, r5, lr, pc}
	.word	0xe3a00000	@ 94: mov r0, #0
	.word	0xe92d41ff	@ 98: push {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
	.word	0xe1a00005	@ 9c: mov r0, r5
	.word	0xe080100b	@ a0: add r1, r0, fp
	.word	0xe28f2098	@ a4: add r2, pc, #152
	.word	0xe28f304c	@ a8: add r3, pc, #76
	.word	0xe3a04004	@ ac: mov r4, #4
	.word	0xe59f50a4	@ b0: ldr r5, [pc, #164]
	.word	0xeb000002	@ b4: bl 0xc4
	.word	0xe28f2090	@ b8: add r2, pc, #144
	.word	0xeb000000	@ bc: bl 0xc4
	.word	0xe8bd81ff	@ c0: pop {r0, r1, r2, r3, r4, r5, r6, r7, r8, pc}
	.word	0xe92d41ff	@ c4: push {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
	.word	0xfa000024	@ c8: blx 0x160
	.word	0xe3500000	@ cc: cmp r0, #0
	.word	0x0afffffa	@ d0: beq 0xc0
	.word	0xe0406004	@ d4: sub r6, r0, r4
	.word	0xfb000027	@ d8: blx 0x17e
	.word	0xe38774eb	@ dc: orr r7, r7, #-352321536
	.word	0xe5867000	@ e0: str r7, [r6]
	.word	0xee076f3e	@ e4: mcr 15, 0, r6, cr7, cr14, {1}
	.word	0xe3550000	@ e8: cmp r5, #0
	.word	0x12466004	@ ec: subne r6, r6, #4
	.word	0x15865000	@ f0: strne r5, [r6]
	.word	0x1e076f3e	@ f4: mcrne 15, 0, r6, cr7, cr14, {1}
	.word	0xeafffff2	@ f8: b 0xc8
	.word	0xe58de004	@ fc: str lr, [sp, #4]
	.word	0xe92d100f	@ 100: push {r0, r1, r2, r3, ip}
	.word	0xe1a01004	@ 104: mov r1, r4
	.word	0xe3510902	@ 108: cmp r1, #32768
	.word	0x33a01902	@ 10c: movcc r1, #32768
	.word	0xefc0def3	@ 110: svc 0x00c0def3
	.word	0xefc0def4	@ 114: svc 0x00c0def4
	.word	0xefc0def5	@ 118: svc 0x00c0def5
	.word	0xe59f2004	@ 11c: ldr r2, [pc, #4]
	.word	0xe12fff32	@ 120: blx r2
	.word	0xe8bdd00f	@ 124: pop {r0, r1, r2, r3, ip, lr, pc}
	.word	0xefc0def1	@ 128: svc 0x00c0def1
	.word	0x3afffff8	@ 12c: bcc 0x114
	.word	0xe5802004	@ 130: str r2, [r0, #4]
	.word	0xe5802000	@ 134: str r2, [r0]
	.word	0x3affffae	@ 138: bcc 0xfffffff8
	.word	0xe3a00000	@ 13c: mov r0, #0
	.word	0xe28dd008	@ 140: add sp, sp, #8
	.word	0xe5c101ad	@ 144: strb r0, [r1, #429]
	.word	0xe5c101ae	@ 148: strb r0, [r1, #430]
	.word	0xe5c101af	@ 14c: strb r0, [r1, #431]
	.word	0xe5c211ad	@ 150: strb r1, [r2, #429]
	.word	0xe5c201ae	@ 154: strb r0, [r2, #430]
	.word	0xe5c201af	@ 158: strb r0, [r2, #431]
	.word	0xe92dc000	@ 15c: push {lr, pc}
	.word	0xca1cb5fc	@ 160: bgt 0x72d958
	.word	0xd2084288	@ 164: andle r4, r8, #136, 4
	.word	0x42aac8e0	@ 168: adcmi ip, sl, #224, 16
	.word	0x42b3d103	@ 16c: adcsmi sp, r3, #-1073741824
	.word	0x42bcd101	@ 170: adcsmi sp, ip, #1073741824
	.word	0x3808d002	@ 174: stmdacc r8, {r1, ip, lr, pc}
	.word	0x2000e7f4	@ 178: strdcs lr, [r0], -r4
	.word	0x1b9fbdfc	@ 17c: blne 0xfe7ef974
	.word	0x01bf3f08	@ 180: @ <UNDEFINED> instruction: 0x01bf3f08
	.word	0x47700a3f	@ 184: @ <UNDEFINED> instruction: 0x47700a3f
.end
