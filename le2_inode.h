#ifndef LIVEE2FS_INODE

#define LIVEE2FS_INODE

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define type_indictaor name_length_high8
typedef struct __attribute__((packed)) _inode {
	uint16_t type_permissions;
	uint16_t user_id;
	uint32_t size_lower;
	uint32_t last_access_time;
	uint32_t creation_time;
	uint32_t last_modified_time;
	uint32_t deletion_time;
	uint16_t group_id;
	uint16_t hardlink_count;
	uint32_t sector_count;
	uint32_t flags;
	uint32_t os_value1;
	uint32_t direct_pointers[12];
	uint32_t singly_indirect_pointer;
	uint32_t doubly_indirect_pointer;
	uint32_t triply_indirect_pointer;
	uint32_t generation_number;
	uint32_t ext_attributes;
	uint32_t size_upper;
	uint32_t fragment_block;
	uint8_t  fragment_number;
	uint8_t  fragment_size;
	uint8_t  os_value2[10];
} inode;


int32_t le2fs_get_inode(le2fs *fs, uint32_t inode_number, inode *node) ;
void le2fs_dump_inode(inode *node) ;

#endif
