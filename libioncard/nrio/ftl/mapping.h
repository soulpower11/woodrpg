#ifndef NRIO_FTL_MAPPING_H
#define NRIO_FTL_MAPPING_H

#include "../nrio.h"

/* Internal block translation and allocation shared by the FTL modules. */
int nrio_init_nand_geometry(u32 block_size, u16 blocks, u32 data_base, u32 mode);
void nrio_load_zone(void);
bool nrio_lookup_mapped_sector(u32 sector, u32 *address);
void nrio_load_physical_block_table(void);
void nrio_clear_block_map(void);
u8 nrio_classify_physical_block(u8 block);
/* Wood: a complete block with the same number as another one. The power was off after the new block was complete and before the old one
 * was erased. Only one is used; the other one is erased with the next write here, or it could come back later. */
#define NRIO_BLOCK_TWIN 0xfb
/* Free, and this driver has already erased it. */
#define NRIO_BLOCK_ERASED 0xfd
u8 nrio_find_free_block(void);
u8 nrio_allocate_free_block(void);
u8 nrio_check_spare_markers(void);
void nrio_set_spare_markers(void);
unsigned nrio_write_page_marker(u32 page);
u32 nrio_retry_block_erase(u32 block);
u32 nrio_replace_pending_block(void);
u32 nrio_release_block(u8 block);
void nrio_commit_pending_block(void);
int nrio_write_sector_with_mapping(void);
void nrio_read_sector_with_mapping(void);
bool nrio_reload_validated_table(void);

#endif
