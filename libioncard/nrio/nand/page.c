#include "../ftl/state.h"
#include "page.h"
#include "../card/bus.h"
#include "../ftl/mapping.h"

void nrio_clear_block_map(void)
{
    u32 index;
    for (index = 0; index != 62; ++index) {
        nrio_logical_block_map[index] = 0xff;
    }
}

void nrio_set_nand_address(u32 address)
{
    nrio_nand_address = address;
}

/* A zone-local slot maps to a physical erase block relative to the data base. */
void nrio_select_physical_page(u32 block, u32 page)
{
    nrio_nand_address = nrio_nand_data_base +
        ((nrio_physical_block_table[block] * nrio_pages_per_block + page) << 11);
}

u8 nrio_find_free_block(void)
{
    u8 index = nrio_zone_free_cursor[nrio_current_zone];
    do {
        if (nrio_free_block_table[index] == 0xff || nrio_free_block_table[index] == NRIO_BLOCK_ERASED) {
            return index;
        }
        ++index;
        if (index >= 64) {
            index = 0;
        }
    } while (index != nrio_zone_free_cursor[nrio_current_zone]);
    return 0;
}

unsigned nrio_decode_nand_status(void)
{
    u8 status = nrio_read_status();
    if ((status & 0x40) == 0) {
        return 2;
    }
    if (status & 0x80) {
        return (status & 1) ? 2 : 0;
    }
    return 3;
}

/* Wood: an erase or a write which was cut off leaves a block that is neither free nor in use. A zone has only 2 spare
 * blocks, so without this every write to it can fail. Erase only a block without any data, or with data of a logical
 * block that has another complete copy. A block that starts right and has an empty end is an unfinished write. It can
 * have the newest data, so it always stays. */
static bool block_is_unused(u8 block)
{
    u8 logical = 0xff;
    bool starts = false;
    for (unsigned i = 0; i < 62; ++i) if (nrio_logical_block_map[i] == block) return false;
    if (block == nrio_pending_physical_block || block == nrio_old_physical_block) return false;
    for (u32 page = 0; page < nrio_pages_per_block; ++page) {
        nrio_select_physical_page(block, page);
        nrio_page_operation(NRIO_PAGE_READ_PAGE_MARKER);
        if (nrio_bus_fault) return false;
        const u8 marks = nrio_check_spare_markers();
        if (starts && page == nrio_page_in_block_mask && marks != 0) return false;
        if (marks != 0) continue;
        if (!page) starts = true;
        if (nrio_spare[11] >= 62 || (logical != 0xff && logical != nrio_spare[11])) return false;
        logical = nrio_spare[11];
    }
    return logical == 0xff || nrio_logical_block_map[logical] < 64;
}

static u8 nrio_reclaim_block(void)
{
    for (unsigned block = 0; block < 64; ++block) {
        if (nrio_free_block_table[block] != 0xfe || !block_is_unused(block)) continue;
        if (nrio_bus_fault) break;
        if (nrio_release_block(block) != 0) continue; // the chip says it is bad
        nrio_free_block_table[block] = 0;
        return block;
    }
    return 0xff;
}

/* Scan starting at the zone cursor, erasing a candidate before returning it.
 * Failed candidates become unavailable and 0xff means no block was obtained. */
u8 nrio_allocate_free_block(void)
{
    u8 block = nrio_zone_free_cursor[nrio_current_zone];

    for (unsigned twin = 0; twin < 64; ++twin)
        if (nrio_free_block_table[twin] == NRIO_BLOCK_TWIN) nrio_release_block(twin);

    do {
        // Wood: erased since the start of this program, so not a second time. It is not known what happened to the others
        if (nrio_free_block_table[block] == NRIO_BLOCK_ERASED) {
            nrio_free_block_table[block] = 0;
            nrio_zone_free_cursor[nrio_current_zone] = block;
            return block;
        }
        if (nrio_free_block_table[block] == 0xff) {
            nrio_select_physical_page(block, 0);
            nrio_page_operation(NRIO_PAGE_ERASE_BLOCK);
            u32 status = nrio_decode_nand_status();
            if (nrio_bus_fault) return 0xff;
            if (status == 0) {
                nrio_free_block_table[block] = status;
                nrio_zone_free_cursor[nrio_current_zone] = block;
                return block;
            }
            nrio_free_block_table[block] = 0xfe;
        }
        ++block;
        if (block >= 64) {
            block = 0;
        }
    } while (nrio_zone_free_cursor[nrio_current_zone] != block);

    return nrio_reclaim_block();
}
