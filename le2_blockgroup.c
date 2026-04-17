#include "le2_fs.h"
#include <string.h>
#include <alloca.h>

int32_t le2fs_blockgroup_descriptor_get(
	le2fs *fs, 
	uint32_t blockgroup_number,
	blockgroup_descriptor *bgd ) {

	uint32_t bgd_table_block = fs->sb.sbf.superblock_number + 1;	
	uint32_t block_size = fs->sb.sbf.block_size;
	uint32_t descriptors_per_block = block_size / sizeof(blockgroup_descriptor);
	uint32_t descriptor_block = blockgroup_number / descriptors_per_block;
	uint32_t descriptor_offset = blockgroup_number % descriptors_per_block; 
	uint8_t *block_buffer = alloca(block_size);
	int32_t result = le2fs_read_block(fs, bgd_table_block+descriptor_block, block_buffer);
	if( result <= 0 ) {
		return 0;
	}
	
	memcpy(
		bgd,
		block_buffer + (descriptor_offset * sizeof(blockgroup_descriptor)), 
		sizeof(blockgroup_descriptor) 
	);
	return 1;
}

void le2fs_blockgroup_descriptor_dump(blockgroup_descriptor *bgd) {
	printf("block_bitmap_address: %u\n", bgd->block_bitmap_address);
	printf("inode_bitmap_address: %u\n", bgd->inode_bitmap_address);
	printf("inode_table_address: %u\n", bgd->inode_table_address);
	printf("unallocated_blocks: %hu\n", bgd->unallocated_blocks);
	printf("unallocated_inodes: %hu\n", bgd->unallocated_inodes);
	printf("directories: %hu\n"   , bgd->directories);
}	


