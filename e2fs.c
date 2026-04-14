#include "e2fs.h"
#include <string.h>
#include <alloca.h>

le2fs *le2fs_openfs(char *filename) {
	uint8_t buffer[ LIVE_E2FS_SECTOR_SIZE ];
	le2fs *e2fs = malloc(sizeof(le2fs));
	if( e2fs == NULL ) { 
		return NULL;
	}
	e2fs->fs = fopen(filename,"r+");
	if (e2fs->fs == NULL) {
		free( e2fs);
		return NULL;
	}
	

	// I think all media uses sectors that are a power of 2 in size
	// so the first byte offset should always be 0, and the last should
	// always be sector size - 1. The only esception would be if sector
	// size is 2048 or greater
	uint32_t first_sector, first_byte_offset;
	first_sector = LIVE_SUPERCLUSTER_START / LIVE_E2FS_SECTOR_SIZE;
	first_byte_offset = LIVE_SUPERCLUSTER_START % LIVE_E2FS_SECTOR_SIZE;

	uint32_t last_sector, last_byte_offset;
	last_sector = LIVE_SUPERCLUSTER_END / LIVE_E2FS_SECTOR_SIZE;
	last_byte_offset = LIVE_SUPERCLUSTER_END % LIVE_E2FS_SECTOR_SIZE;
		
	printf("first sector: %u, first byte offset: %u\n", first_sector, first_byte_offset);
	printf("last sector: %u, last byte offset: %u\n", last_sector, last_byte_offset);
	
	int sb_index = 0;
	for( int sector = first_sector; sector <= last_sector; ++sector) {
		int first_byte=0;
		int last_byte=LIVE_E2FS_SECTOR_SIZE;
		if( sector == first_sector ) {
			first_byte = first_byte_offset;
		}
		if( sector == last_sector ) {
			last_byte = last_byte_offset+1;
		}
		int count = last_byte - first_byte;

		printf("first_byte %u, count %u\n", first_byte, count);
		
		le2fs_read_sector(e2fs,sector,buffer);
		
		memcpy(&(e2fs->sb.buffer[sb_index]), &buffer[first_byte], count); 
		sb_index+=count;
	}
	e2fs->sb.sbf.block_size = 1024 << e2fs->sb.sbf.block_size;
	e2fs->sb.sbf.fragment_size = 1024 << e2fs->sb.sbf.fragment_size;
	
	//uint8_t *block_buffer = alloca(e2fs->sb.sbf.block_size);


	return e2fs;
}

void le2fs_closefs(le2fs *e2fs) {
	fclose(e2fs->fs);
	free(e2fs);
}

int le2fs_read_sector(le2fs *e2fs, uint32_t sector, uint8_t *buffer) {
	static uint32_t last_sector;
	static uint8_t sector_buffer[LIVE_E2FS_SECTOR_SIZE];
	//printf("read_sector sector: %u buffer %llx\n",sector, buffer);
	//printf("read_sector sector*size: %u\n", sector*LIVE_E2FS_SECTOR_SIZE);
	int32_t result = LIVE_E2FS_SECTOR_SIZE;
	if( last_sector != sector) {
		fseek(e2fs->fs, sector * LIVE_E2FS_SECTOR_SIZE, SEEK_SET);
		result = fread(sector_buffer, LIVE_E2FS_SECTOR_SIZE, 1, e2fs->fs);
	}
	memcpy(buffer, sector_buffer, LIVE_E2FS_SECTOR_SIZE);
	return result;
} 


// le2fs_read_bytes will start reading bytes at block + startoffset and continue 'til length is reached.
// this function will cross block boundries as necessary
int le2fs_read_bytes(le2fs *e2fs, uint32_t start_block, uint32_t start_offset, uint32_t length, void *buffer) {
	uint8_t sector_buffer[LIVE_E2FS_SECTOR_SIZE];
	uint32_t sectors_per_block = e2fs->sb.sbf.block_size / LIVE_E2FS_SECTOR_SIZE;
	uint32_t sector = start_block * sectors_per_block;
	sector += start_offset / LIVE_E2FS_SECTOR_SIZE;
	uint32_t offset = start_offset % LIVE_E2FS_SECTOR_SIZE;
	uint32_t buffer_index = 0;
	while(length > 0) {
		int32_t result = le2fs_read_sector(e2fs, sector, sector_buffer);
		if (result <= 0) return result;
		int32_t bytes_to_copy = LIVE_E2FS_SECTOR_SIZE;
		if (offset) { 
			bytes_to_copy -= offset;
		}
		if (bytes_to_copy > length) {
			bytes_to_copy = length;
		}
		memcpy(buffer+buffer_index, &sector_buffer[offset], bytes_to_copy);
		offset = 0;
		length -= bytes_to_copy;
		buffer_index += bytes_to_copy;
	}
	return buffer_index;
}

int le2fs_read_block(le2fs *e2fs, uint32_t block, uint8_t *buffer) {
	//printf("read_block block: %u buffer %llx\n",block, buffer);
	uint32_t sectors_per_block = e2fs->sb.sbf.block_size / LIVE_E2FS_SECTOR_SIZE;
	uint32_t first_sector = block * sectors_per_block;
	for(int count = 0; count < sectors_per_block ; count++) {
		int32_t result = le2fs_read_sector(e2fs, first_sector + count, &buffer[count*LIVE_E2FS_SECTOR_SIZE]);
		if(result < 0) {
			//TODO put error handling here
			return result;
		}
	}
	return e2fs->sb.sbf.block_size;	
}

void e2fs_info_dump( le2fs *fs) {
	printf("Superblock:\n");
	printf("\ttotal_inodes: %u\n", fs->sb.sbf.total_inodes);
	printf("\ttotal_blocks: %u\n", fs->sb.sbf.total_blocks);
	printf("\tsuperuser_reserved_blocks: %u\n", fs->sb.sbf.superuser_reserved_blocks);
	printf("\ttotal_unallocated_blocks: %u\n", fs->sb.sbf.total_unallocated_blocks);
	printf("\ttotal_unallocated_inodes: %u\n", fs->sb.sbf.total_unallocated_inodes);
	printf("\tsuperblock_number: %u\n", fs->sb.sbf.superblock_number);
	printf("\tblock_size: %u\n", fs->sb.sbf.block_size);
	printf("\tfragment_size: %u\n", fs->sb.sbf.fragment_size);
	printf("\tblocks_per_group: %u\n", fs->sb.sbf.blocks_per_group);
	printf("\tfragments_per_group: %u\n", fs->sb.sbf.fragments_per_group);
	printf("\tinodes_per_group: %u\n", fs->sb.sbf.inodes_per_group);
	printf("\tlast_mount_time: %u\n", fs->sb.sbf.last_mount_time);
	printf("\tlast_written_time: %u\n", fs->sb.sbf.last_written_time);
	printf("\tmounts_since_check: %u\n", fs->sb.sbf.mounts_since_check);
	printf("\tmounts_allow_before_check: %u\n", fs->sb.sbf.mounts_allow_before_check);
	printf("\text2_signature: %u\n", fs->sb.sbf.ext2_signature);
	printf("\tfs_state: %u\n", fs->sb.sbf.fs_state);
	printf("\terror_action: %u\n", fs->sb.sbf.error_action);
	printf("\tversion_minor: %u\n", fs->sb.sbf.version_minor);
	printf("\tlast_check_time: %u\n", fs->sb.sbf.last_check_time);
	printf("\ttime_between_checks: %u\n", fs->sb.sbf.time_between_checks);
	printf("\tos_id: %u\n", fs->sb.sbf.os_id);
	printf("\tver_major: %u\n", fs->sb.sbf.ver_major);
	printf("\treserved_user: %u\n", fs->sb.sbf.reserved_user);
	printf("\treserved_group: %u\n", fs->sb.sbf.reserved_group);
	printf("\tfirst_unreserved_inode: %u\n", fs->sb.sbf.first_unreserved_inode);
	printf("\tinode_struct_size: %u\n", fs->sb.sbf.inode_struct_size);
	printf("\tthis_blockgroup: %u\n", fs->sb.sbf.this_blockgroup);
	printf("\toptional_features: %u\n", fs->sb.sbf.optional_features);
	printf("\trequired_features: %u\n", fs->sb.sbf.required_features);
	printf("\treadonly_features: %u\n", fs->sb.sbf.readonly_features);
	printf("\tcompression_used: %u\n", fs->sb.sbf.compression_used);
	printf("\tfile_blocks_preallocated: %u\n", fs->sb.sbf.file_blocks_preallocated);
	printf("\tdirectory_blocks_preallocated: %u\n", fs->sb.sbf.directory_blocks_preallocated);
	//printf("\txxxxxxxxxx;: %u\n", fs->sb.sbf.xxxxxxxxxx;);
	printf("\tjournal_inode: %u\n", fs->sb.sbf.journal_inode);
	printf("\tjournal_device: %u\n", fs->sb.sbf.journal_device);
	printf("\tophaned_inode_head: %u\n", fs->sb.sbf.ophaned_inode_head);
}

int32_t le2fs_get_blockgroup_descriptor(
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

void le2fs_dump_blockgroup_descriptor(blockgroup_descriptor *bgd) {
	printf("block_bitmap_address: %u\n", bgd->block_bitmap_address);
	printf("inode_bitmap_address: %u\n", bgd->inode_bitmap_address);
	printf("inode_table_address: %u\n", bgd->inode_table_address);
	printf("unallocated_blocks: %hu\n", bgd->unallocated_blocks);
	printf("unallocated_inodes: %hu\n", bgd->unallocated_inodes);
	printf("directories: %hu\n"   , bgd->directories);
}	

int32_t le2fs_get_inode(le2fs *fs, uint32_t inode_number, inode *node) {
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

void le2fs_dump_inode(inode *node) {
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

int le2fs_directory_get_entry(
		le2fs *fs, 
		uint32_t block, 
		uint32_t offset, 
		directory_entry *dir_ent) {
	uint32_t result = le2fs_read_bytes(fs, block, offset, 64, dir_ent);
	if(result <= 0) return 0;
	if(! dir_ent->inode) return 0;
	uint32_t name_length = 0;
	if( ! (fs->sb.sbf.required_features & 2) ) {
		name_length += (dir_ent->name_length_high8 << 8);
	}
	name_length += dir_ent->name_length_low8;
	result = le2fs_read_bytes(
		fs, 
		block, 
		offset + 8, 
		name_length, 
		dir_ent->name);
	dir_ent->name[name_length]=0;
	return result;
}
	
void le2fs_directory_dump(le2fs *fs, inode *node) {
	directory_entry dir_ent;
	for(int i = 0; i < 12 ; ++i) {
		printf("block %u\n", i);
		if(! node->direct_pointers[i]) break;
		uint32_t offset = 0;
		while( le2fs_directory_get_entry(
			fs, node->direct_pointers[i], offset, &dir_ent ) > 0 ) {
			offset += dir_ent.this_entry_size;
			printf("##############\n");
			printf("inode %u\n", dir_ent.inode);
			printf("this entry size: %hu\n", dir_ent.this_entry_size);
			printf("name_length_low8: %hhu\n", dir_ent.name_length_low8);
			printf("name: %s\n", dir_ent.name);
			
			if(offset >= fs->sb.sbf.block_size) break;
		}
	}
}

int main (int argc, char ** argv) {
	uint8_t buffer[1024];
	le2fs *fs = le2fs_openfs("testfs");
	e2fs_info_dump(fs);
	inode *node = alloca(sizeof(inode));
	le2fs_get_inode(fs, 2, node);
	le2fs_dump_inode(node);
	le2fs_directory_dump(fs, node);
	le2fs_closefs(fs);
	return 0;
}	


