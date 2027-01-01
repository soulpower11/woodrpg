// Wood: ARM code, Thumb is too slow for these loops
#pragma GCC target("arm")
#include "../ftl/state.h"
#include "bus.h"
#include "fifo.h"
#include "nand_ecc.h"

enum { FIFO_STALL_POLLS = 1 << 20, SECTOR_WORDS = 128 };

static inline __attribute__((always_inline)) bool fifo_ready(unsigned *remaining)
{
    for (;;) {
        const u32 status = REG_ROMCTRL;
        if (status & CARD_DATA_READY) return true;
        if (!(status & (u32)CARD_BUSY) || --*remaining == 0) {
            nrio_latch_bus_fault();
            return false;
        }
    }
}

/* Drain exactly one sector, then wait for the bus transaction to end. */
__attribute__((optimize("O2"), noinline))
bool nrio_fifo_read(u32 *output)
{
    unsigned remaining = FIFO_STALL_POLLS;
    u32 *end = output + SECTOR_WORDS;
    do {
        if (!fifo_ready(&remaining)) return false;
        *output++ = REG_CARD_DATA_RD;
    } while (output != end);
    return nrio_wait_card_idle();
}

/* The command frame sends input[0]. Shift the remaining stream by one byte
 * using adjacent aligned words. The last FIFO word ends in an FF pad byte.
 * Every source word, including the one used for padding, is in bounds.
 */
typedef u32 SectorWord __attribute__((may_alias));

bool nrio_fifo_write(const u8 *input)
{
    unsigned remaining = FIFO_STALL_POLLS;
    if ((uintptr_t)input & 3u) {
        ++input;
        for (unsigned i = 0; i < SECTOR_WORDS - 1; ++i, input += 4) {
            if (!fifo_ready(&remaining)) return false;
            REG_CARD_DATA_RD = input[0] | ((u32)input[1] << 8) |
                               ((u32)input[2] << 16) | ((u32)input[3] << 24);
        }
        if (!fifo_ready(&remaining)) return false;
        REG_CARD_DATA_RD = input[0] | ((u32)input[1] << 8) |
                           ((u32)input[2] << 16) | 0xff000000u;
    } else {
        const SectorWord *word = (const SectorWord *)input;
        u32 previous = *word++;
        for (unsigned i = 0; i < SECTOR_WORDS - 1; ++i) {
            const u32 next = *word++;
            if (!fifo_ready(&remaining)) return false;
            REG_CARD_DATA_RD = (previous >> 8) | (next << 24);
            previous = next;
        }
        if (!fifo_ready(&remaining)) return false;
        REG_CARD_DATA_RD = (previous >> 8) | 0xff000000u;
    }
    return nrio_wait_card_idle();
}

/* Accumulate parity over the 512 data bytes, separately from FIFO framing. */
__attribute__((noinline))
void nrio_fifo_ecc(const u8 *input, u8 *ecc)
{
    // The public sector callbacks bounce unaligned buffers before ECC I/O.
#ifdef XULU_BRIDGE
    nrio_calculate_sector_ecc((const SectorWord *)input, ecc);
#else
    const SectorWord *words = (const SectorWord *)input;
    u32 all = 0, bit0 = 0, bit1 = 0, bit2 = 0, row = 0, i = 0;
    u32 parity = 0x6996; // bit n: n has an odd number of ones
    // Eight words in each round. Arm7 has no cache, so few instructions and loads of four words are much faster there
    asm volatile(
        ".syntax unified\n"
        "1:\n"
        "ldmia %[words]!,{r4-r7}\n"
        "eor r4,r4,r5\n"
        "eor r5,r5,r7\n"
        "eor r6,r6,r7\n"
        "eor %[bit0],%[bit0],r5\n"
        "eor %[bit1],%[bit1],r6\n"
        "eor r8,r4,r6\n"
        "ldmia %[words]!,{r4-r7}\n"
        "eor r4,r4,r5\n"
        "eor r5,r5,r7\n"
        "eor r6,r6,r7\n"
        "eor %[bit0],%[bit0],r5\n"
        "eor %[bit1],%[bit1],r6\n"
        "eor r4,r4,r6\n"
        "eor %[bit2],%[bit2],r4\n"
        "eor r8,r8,r4\n"
        "eor %[all],%[all],r8\n"
        "eor r8,r8,r8,lsr #16\n"
        "eor r8,r8,r8,lsr #8\n"
        "eor r8,r8,r8,lsr #4\n"
        "and r8,r8,#15\n"
        "mov r8,%[parity],lsr r8\n"
        "tst r8,#1\n"
        "eorne %[row],%[row],%[i]\n"
        "add %[i],%[i],#1\n"
        "tst %[i],#16\n"
        "beq 1b\n"
        : [words] "+r"(words), [all] "+r"(all), [bit0] "+r"(bit0), [bit1] "+r"(bit1), [bit2] "+r"(bit2), [row] "+r"(row), [i] "+r"(i)
        : [parity] "r"(parity) : "r4", "r5", "r6", "r7", "r8", "cc", "memory");
    finish_ecc(ecc, all, bit0, bit1, bit2, row, odd_parity(all));
#endif
}
