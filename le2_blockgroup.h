#ifndef LIVEE2FS_BLOCKGROUP

#define LIVEE2FS_BLOCKGROUP

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "le2_fs.h"

typedef struct __attribute__((packed)) _blockgroup_descriptor {
	uint32_t block_bitmap_address;
	uint32_t inode_bitmap_address;
	uint32_t inode_table_address;
	uint16_t unallocated_blocks;
	uint16_t unallocated_inodes;
	uint16_t directories;
	uint8_t unused[14];
} blockgroup_descriptor;

int32_t le2fs_blockgroup_descriptor_get(
	le2fs *fs, 
	uint32_t blockgroup_number,
	blockgroup_descriptor *bgd ) ;

void le2fs_blockgroup_descriptor_dump(blockgroup_descriptor *bgd) ;
#endif
