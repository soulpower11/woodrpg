@ unprot_020: recovered from the wood rpg 1.62 binary. Raw words with an ARM
@ disassembly for reference (thumb parts and data show as nonsense or .word).
	.arm
	.word	0xe1a00004	@ 0: mov r0, r4
	.word	0xe92d403f	@ 4: push {r0, r1, r2, r3, r4, r5, lr}
	.word	0xe28d2028	@ 8: add r2, sp, #40
	.word	0xe8920003	@ c: ldm r2, {r0, r1}
	.word	0xe0801001	@ 10: add r1, r0, r1
	.word	0xe28f2f4a	@ 14: add r2, pc, #296
	.word	0xe28f305c	@ 18: add r3, pc, #92
	.word	0xe3a04004	@ 1c: mov r4, #4
	.word	0xe59f514c	@ 20: ldr r5, [pc, #332]
	.word	0xeb00002c	@ 24: bl 0xdc
	.word	0xe28f2e12	@ 28: add r2, pc, #288
	.word	0xe28f3078	@ 2c: add r3, pc, #120
	.word	0xe3a04008	@ 30: mov r4, #8
	.word	0xe3a05000	@ 34: mov r5, #0
	.word	0xeb000027	@ 38: bl 0xdc
	.word	0xe8bd803f	@ 3c: pop {r0, r1, r2, r3, r4, r5, pc}
	.word	0xe8bd0004	@ 40: ldmfd sp!, {r2}
	.word	0xe92d003f	@ 44: push {r0, r1, r2, r3, r4, r5}
	.word	0xe8920003	@ 48: ldm r2, {r0, r1}
	.word	0xe0801001	@ 4c: add r1, r0, r1
	.word	0xe28f20ec	@ 50: add r2, pc, #236
	.word	0xe28f3020	@ 54: add r3, pc, #32
	.word	0xe3a04004	@ 58: mov r4, #4
	.word	0xe59f5110	@ 5c: ldr r5, [pc, #272]
	.word	0xeb00001d	@ 60: bl 0xdc
	.word	0xe28f20e4	@ 64: add r2, pc, #228
	.word	0xe28f303c	@ 68: add r3, pc, #60
	.word	0xe3a04008	@ 6c: mov r4, #8
	.word	0xe3a05000	@ 70: mov r5, #0
	.word	0xeb000018	@ 74: bl 0xdc
	.word	0xe8bd803f	@ 78: pop {r0, r1, r2, r3, r4, r5, pc}
	.word	0xe5802004	@ 7c: str r2, [r0, #4]
	.word	0xe5802000	@ 80: str r2, [r0]
	.word	0xe58de004	@ 84: str lr, [sp, #4]
	.word	0xe92d003f	@ 88: push {r0, r1, r2, r3, r4, r5}
	.word	0xe1a01005	@ 8c: mov r1, r5
	.word	0xe2410010	@ 90: sub r0, r1, #16
	.word	0xe28f20b4	@ 94: add r2, pc, #180
	.word	0xe28f300c	@ 98: add r3, pc, #12
	.word	0xe3a04008	@ 9c: mov r4, #8
	.word	0xe3a05000	@ a0: mov r5, #0
	.word	0xeb00000c	@ a4: bl 0xdc
	.word	0xe8bdc03f	@ a8: pop {r0, r1, r2, r3, r4, r5, lr, pc}
	.word	0xe3a00000	@ ac: mov r0, #0
	.word	0xe92d41ff	@ b0: push {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
	.word	0xe1a00005	@ b4: mov r0, r5
	.word	0xe080100b	@ b8: add r1, r0, fp
	.word	0xe28f2098	@ bc: add r2, pc, #152
	.word	0xe28f304c	@ c0: add r3, pc, #76
	.word	0xe3a04004	@ c4: mov r4, #4
	.word	0xe59f50a4	@ c8: ldr r5, [pc, #164]
	.word	0xeb000002	@ cc: bl 0xdc
	.word	0xe28f2090	@ d0: add r2, pc, #144
	.word	0xeb000000	@ d4: bl 0xdc
	.word	0xe8bd81ff	@ d8: pop {r0, r1, r2, r3, r4, r5, r6, r7, r8, pc}
	.word	0xe92d41ff	@ dc: push {r0, r1, r2, r3, r4, r5, r6, r7, r8, lr}
	.word	0xfa000024	@ e0: blx 0x178
	.word	0xe3500000	@ e4: cmp r0, #0
	.word	0x0afffffa	@ e8: beq 0xd8
	.word	0xe0406004	@ ec: sub r6, r0, r4
	.word	0xfb000027	@ f0: blx 0x196
	.word	0xe38774eb	@ f4: orr r7, r7, #-352321536
	.word	0xe5867000	@ f8: str r7, [r6]
	.word	0xee076f3e	@ fc: mcr 15, 0, r6, cr7, cr14, {1}
	.word	0xe3550000	@ 100: cmp r5, #0
	.word	0x12466004	@ 104: subne r6, r6, #4
	.word	0x15865000	@ 108: strne r5, [r6]
	.word	0x1e076f3e	@ 10c: mcrne 15, 0, r6, cr7, cr14, {1}
	.word	0xeafffff2	@ 110: b 0xe0
	.word	0xe58de004	@ 114: str lr, [sp, #4]
	.word	0xe92d100f	@ 118: push {r0, r1, r2, r3, ip}
	.word	0xe1a01004	@ 11c: mov r1, r4
	.word	0xe3510902	@ 120: cmp r1, #32768
	.word	0x33a01902	@ 124: movcc r1, #32768
	.word	0xefc0def3	@ 128: svc 0x00c0def3
	.word	0xefc0def4	@ 12c: svc 0x00c0def4
	.word	0xefc0def5	@ 130: svc 0x00c0def5
	.word	0xe59f2004	@ 134: ldr r2, [pc, #4]
	.word	0xe12fff32	@ 138: blx r2
	.word	0xe8bdd00f	@ 13c: pop {r0, r1, r2, r3, ip, lr, pc}
	.word	0xefc0def1	@ 140: svc 0x00c0def1
	.word	0x3afffff8	@ 144: bcc 0x12c
	.word	0xe5802004	@ 148: str r2, [r0, #4]
	.word	0xe5802000	@ 14c: str r2, [r0]
	.word	0x3affffae	@ 150: bcc 0x10
	.word	0xe3a00000	@ 154: mov r0, #0
	.word	0xe28dd008	@ 158: add sp, sp, #8
	.word	0xe5c101ad	@ 15c: strb r0, [r1, #429]
	.word	0xe5c101ae	@ 160: strb r0, [r1, #430]
	.word	0xe5c101af	@ 164: strb r0, [r1, #431]
	.word	0xe5c211ad	@ 168: strb r1, [r2, #429]
	.word	0xe5c201ae	@ 16c: strb r0, [r2, #430]
	.word	0xe5c201af	@ 170: strb r0, [r2, #431]
	.word	0xe92dc000	@ 174: push {lr, pc}
	.word	0xca1cb5fc	@ 178: bgt 0x72d970
	.word	0xd2084288	@ 17c: andle r4, r8, #136, 4
	.word	0x42aac8e0	@ 180: adcmi ip, sl, #224, 16
	.word	0x42b3d103	@ 184: adcsmi sp, r3, #-1073741824
	.word	0x42bcd101	@ 188: adcsmi sp, ip, #1073741824
	.word	0x3808d002	@ 18c: stmdacc r8, {r1, ip, lr, pc}
	.word	0x2000e7f4	@ 190: strdcs lr, [r0], -r4
	.word	0x1b9fbdfc	@ 194: blne 0xfe7ef98c
	.word	0x01bf3f08	@ 198: @ <UNDEFINED> instruction: 0x01bf3f08
	.word	0x47700a3f	@ 19c: @ <UNDEFINED> instruction: 0x47700a3f
.end
