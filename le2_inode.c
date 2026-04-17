#include "e2fs.h"
#include "e2fs_inode.h"
#include <string.h>

int32_t le2fs_inode_get(le2fs *fs, uint32_t inode_number, inode *node) {
	if ( inode_number > fs->sb.sbf.total_inodes ) {
		return 0;
	}
	uint32_t block_size = fs->sb.sbf.block_size;
	uint8_t  *block_buffer = alloca(block_size);
	uint32_t blockgroup = (inode_number - 1) / fs->sb.sbf.inodes_per_group;
	uint32_t block_index = (inode_number - 1) % fs->sb.sbf.inodes_per_group;
	blockgroup_descriptor *bgd = alloca(sizeof(bgd));
	if (le2fs_get_blockgroup_descriptor(fs, blockgroup, bgd) <= 0) {
		return 0;
	}
	le2fs_dump_blockgroup_descriptor(bgd);
	printf("%u\n", sizeof(inode));
	uint32_t inode_size = 128;
	if(fs->sb.sbf.ver_major >= 1) {
		inode_size = fs->sb.sbf.inode_struct_size;
	}
	
	uint32_t inodes_per_block = block_size / inode_size;
	
	uint32_t inode_block = bgd->inode_table_address + (block_index / inodes_per_block) ;
	uint32_t inode_offset = (block_index % inodes_per_block) * inode_size;
	
	if(le2fs_read_block(fs, inode_block, block_buffer) <= 0) {
		return 0;
	}
	memcpy(node,&block_buffer[inode_offset],sizeof(inode));
	return 1;
}

void le2fs_inode_dump(inode *node) {
	printf("type_permissions: %hu\n", node->type_permissions);
	printf("user_id: %hu\n", node->user_id);
	printf("size_lower: %u\n", node->size_lower);
	printf("last_access_time: %u\n", node->last_access_time);
	printf("creation_time: %u\n", node->creation_time);
	printf("last_modified_time: %u\n", node->last_modified_time);
	printf("deletion_time: %u\n", node->deletion_time);
	printf("group_id: %hu\n", node->group_id);
	printf("hardlink_count: %hu\n", node->hardlink_count);
	printf("sector_count: %u\n", node->sector_count);
	printf("flags: %u\n", node->flags);
	printf("os_value1: %u\n", node->os_value1);
	for (int i = 0; i < 12; ++i) {
		printf("direct_pointers[%d]: %u\n",i, node->direct_pointers[i]);
	}
	printf("singly_indirect_pointer: %u\n", node->singly_indirect_pointer);
	printf("doubly_indirect_pointer: %u\n", node->doubly_indirect_pointer);
	printf("triply_indirect_pointer: %u\n", node->triply_indirect_pointer);
	printf("generation_number: %u\n", node->generation_number);
	printf("ext_attributes: %u\n", node->ext_attributes);
	printf("size_upper: %u\n", node->size_upper);
	printf("fragment_block: %u\n", node->fragment_block);
	printf("fragment_number: %hhu \n", node->fragment_number);
	printf("fragment_size: %hhu \n", node->fragment_size);
	printf("os_value2[10]: %hhu \n", node->os_value2[10]);
}


