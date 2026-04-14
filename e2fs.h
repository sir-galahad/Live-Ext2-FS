#ifndef LIVEE2FS

#define LIVEE2FS

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define LIVE_SUPERCLUSTER_START 0x400
#define LIVE_SUPERCLUSTER_END   0x7ff
#define LIVE_E2FS_SECTOR_SIZE   512

typedef struct __attribute__((packed)) _superblock_fields {
	uint32_t total_inodes;
	uint32_t total_blocks;
	uint32_t superuser_reserved_blocks;
	uint32_t total_unallocated_blocks;
	uint32_t total_unallocated_inodes;
	uint32_t superblock_number;
	uint32_t block_size;
	uint32_t fragment_size;
	uint32_t blocks_per_group;
	uint32_t fragments_per_group;
	uint32_t inodes_per_group;
	uint32_t last_mount_time;
	uint32_t last_written_time;
	uint16_t mounts_since_check;
	uint16_t mounts_allow_before_check;
	uint16_t ext2_signature;
	uint16_t fs_state;
	uint16_t error_action;
	uint16_t version_minor;
	uint32_t last_check_time;
	uint32_t time_between_checks;
	uint32_t os_id;
	uint32_t ver_major;
	uint16_t reserved_user;
	uint16_t reserved_group;
	// extended superblock fields
	uint32_t first_unreserved_inode;
	uint16_t inode_struct_size;
	uint16_t this_blockgroup;
	uint32_t optional_features;
	uint32_t required_features;
	uint32_t readonly_features;
	char filesystem_id[16];
	char volume_name[16];
	char last_mounted_path[64];
	uint32_t compression_used;
	uint8_t file_blocks_preallocated;
	uint8_t directory_blocks_preallocated;
	uint16_t xxxxxxxxxx; //reserved
	char journal_id[16];
	uint32_t journal_inode;
	uint32_t journal_device;
	uint32_t ophaned_inode_head;
} superblock_fields;

typedef union {
	superblock_fields sbf;
	uint8_t buffer[1024];
} superblock;

typedef struct __attribute__((packed)) _blockgroup_descriptor {
	uint32_t block_bitmap_address;
	uint32_t inode_bitmap_address;
	uint32_t inode_table_address;
	uint16_t unallocated_blocks;
	uint16_t unallocated_inodes;
	uint16_t directories;
	uint8_t unused[14];
} blockgroup_descriptor;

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

typedef struct _le2fs {
	FILE *fs;
	superblock sb;
} le2fs;


#define type_indictaor name_length_high8

typedef struct __attribute__((packed)) _directory_entry {
	uint32_t inode;
	uint16_t this_entry_size;
	uint8_t  name_length_low8;
	uint8_t  name_length_high8;	
	uint8_t  name[0x10000]; // i'll probably never encounter a name this big, but i guess it's possible
} directory_entry;

le2fs *le2fs_openfs(char *filename);
void le2fs_closefs(le2fs *fs);
int le2fs_read_sector(le2fs *fs, uint32_t sector, uint8_t *buffer);
int le2fs_read_block(le2fs *fs, uint32_t block, uint8_t *buffer);
#endif
