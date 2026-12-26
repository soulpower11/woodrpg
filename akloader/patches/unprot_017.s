@ unprot_017: recovered from the wood rpg 1.62 binary. Raw words with an ARM
@ disassembly for reference (thumb parts and data show as nonsense or .word).
	.arm
	.word	0xb5feb082	@ 0: ldrblt fp, [lr, #130]!
	.word	0xcf1faf0a	@ 4: svcgt 0x001faf0a
	.word	0x1d2e3f1c	@ 8: stcne 15, cr3, [lr, #-112]!
	.word	0xc77fa503	@ c: ldrbgt sl, [pc, -r3, lsl #10]!
	.word	0x88004801	@ 10: stmdahi r0, {r0, fp, lr}
	.word	0x46c0bdfe	@ 14: @ <UNDEFINED> instruction: 0x46c0bdfe
	.word	0x027ffc40	@ 18: rsbseq pc, pc, #64, 24
	.word	0xe8bd0004	@ 1c: ldmfd sp!, {r2}
	.word	0xe92d003f	@ 20: push {r0, r1, r2, r3, r4, r5}
	.word	0xe8920003	@ 24: ldm r2, {r0, r1}
	.word	0xe0801001	@ 28: add r1, r0, r1
	.word	0xe28f20ec	@ 2c: add r2, pc, #236
	.word	0xe28f3020	@ 30: add r3, pc, #32
	.word	0xe3a04004	@ 34: mov r4, #4
	.word	0xe59f5110	@ 38: ldr r5, [pc, #272]
	.word	0xeb00001d	@ 3c: bl 0xb8
	.word	0xe28f20e4	@ 40: add r2, pc, #228
	.word	0xe28f303c	@ 44: add r3, pc, #60
	.word	0xe3a04008	@ 48: mov r4, #8
	.word	0xe3a05000	@ 4c: mov r5, #0
	.word	0xeb000018	@ 50: bl 0xb8
	.word	0xe8bd803f	@ 54: pop {r0, r1, r2, r3, r4, r5, pc}
	.word	0xe5802004	@ 58: str r2, [r0, #4]
	.word	0xe5802000	@ 5c: str r2, [r0]
	.word	0xe58de004	@ 60: str lr, [sp, #4]
	.word	0xe92d003f	@ 64: push {r0, r1, r2, r3, r4, r5}
	.word	0xe1a01005	@ 68: mov r1, r5
	.word	0xe2410010	@ 6c: sub r0, r1, #16
	.word	0xe28f20b4	@ 70: add r2, pc, #180
	.word	0xe28f300c	@ 74: add r3, pc, #12
	.word	0xe3a04008	@ 78: mov r4, #8
	.word	0xe3a05000	@ 7c: mov r5, #0
	.word	0xeb00000c	@ 80: bl 0xb8
	.word	0xe8bdc03f	@ 84: pop {r0, r1, r2, r3, r4, r5, lr, pc}
	.word	0xe3a00000	@ 88: mov r0, #0
	.word	0xe92d41ff	@ 8c: push {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
	.word	0xe1a00005	@ 90: mov r0, r5
	.word	0xe080100b	@ 94: add r1, r0, fp
	.word	0xe28f2098	@ 98: add r2, pc, #152
	.word	0xe28f304c	@ 9c: add r3, pc, #76
	.word	0xe3a04004	@ a0: mov r4, #4
	.word	0xe59f50a4	@ a4: ldr r5, [pc, #164]
	.word	0xeb000002	@ a8: bl 0xb8
	.word	0xe28f2090	@ ac: add r2, pc, #144
	.word	0xeb000000	@ b0: bl 0xb8
	.word	0xe8bd81ff	@ b4: pop {r0, r1, r2, r3, r4, r5, r6, r7, r8, pc}
	.word	0xe92d41ff	@ b8: push {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
	.word	0xfa000024	@ bc: blx 0x154
	.word	0xe3500000	@ c0: cmp r0, #0
	.word	0x0afffffa	@ c4: beq 0xb4
	.word	0xe0406004	@ c8: sub r6, r0, r4
	.word	0xfb000027	@ cc: blx 0x172
	.word	0xe38774eb	@ d0: orr r7, r7, #-352321536
	.word	0xe5867000	@ d4: str r7, [r6]
	.word	0xee076f3e	@ d8: mcr 15, 0, r6, cr7, cr14, {1}
	.word	0xe3550000	@ dc: cmp r5, #0
	.word	0x12466004	@ e0: subne r6, r6, #4
	.word	0x15865000	@ e4: strne r5, [r6]
	.word	0x1e076f3e	@ e8: mcrne 15, 0, r6, cr7, cr14, {1}
	.word	0xeafffff2	@ ec: b 0xbc
	.word	0xe58de004	@ f0: str lr, [sp, #4]
	.word	0xe92d100f	@ f4: push {r0, r1, r2, r3, ip}
	.word	0xe1a01004	@ f8: mov r1, r4
	.word	0xe3510902	@ fc: cmp r1, #32768
	.word	0x33a01902	@ 100: movcc r1, #32768
	.word	0xefc0def3	@ 104: svc 0x00c0def3
	.word	0xefc0def4	@ 108: svc 0x00c0def4
	.word	0xefc0def5	@ 10c: svc 0x00c0def5
	.word	0xe59f2004	@ 110: ldr r2, [pc, #4]
	.word	0xe12fff32	@ 114: blx r2
	.word	0xe8bdd00f	@ 118: pop {r0, r1, r2, r3, ip, lr, pc}
	.word	0xefc0def1	@ 11c: svc 0x00c0def1
	.word	0x3afffff8	@ 120: bcc 0x108
	.word	0xe5802004	@ 124: str r2, [r0, #4]
	.word	0xe5802000	@ 128: str r2, [r0]
	.word	0x3affffae	@ 12c: bcc 0xffffffec
	.word	0xe3a00000	@ 130: mov r0, #0
	.word	0xe28dd008	@ 134: add sp, sp, #8
	.word	0xe5c101ad	@ 138: strb r0, [r1, #429]
	.word	0xe5c101ae	@ 13c: strb r0, [r1, #430]
	.word	0xe5c101af	@ 140: strb r0, [r1, #431]
	.word	0xe5c211ad	@ 144: strb r1, [r2, #429]
	.word	0xe5c201ae	@ 148: strb r0, [r2, #430]
	.word	0xe5c201af	@ 14c: strb r0, [r2, #431]
	.word	0xe92dc000	@ 150: push {lr, pc}
	.word	0xca1cb5fc	@ 154: bgt 0x72d94c
	.word	0xd2084288	@ 158: andle r4, r8, #136, 4
	.word	0x42aac8e0	@ 15c: adcmi ip, sl, #224, 16
	.word	0x42b3d103	@ 160: adcsmi sp, r3, #-1073741824
	.word	0x42bcd101	@ 164: adcsmi sp, ip, #1073741824
	.word	0x3808d002	@ 168: stmdacc r8, {r1, ip, lr, pc}
	.word	0x2000e7f4	@ 16c: strdcs lr, [r0], -r4
	.word	0x1b9fbdfc	@ 170: blne 0xfe7ef968
	.word	0x01bf3f08	@ 174: @ <UNDEFINED> instruction: 0x01bf3f08
	.word	0x47700a3f	@ 178: @ <UNDEFINED> instruction: 0x47700a3f
.end
