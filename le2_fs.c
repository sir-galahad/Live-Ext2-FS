#include "le2_fs.h"
#include <string.h>
#include <alloca.h>

le2fs *le2fs_openfs(char *filename) {
	uint8_t buffer[ LEXT2_SECTOR_SIZE ];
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
	first_sector = LEXT2_SUPERCLUSTER_START / LEXT2_SECTOR_SIZE;
	first_byte_offset = LEXT2_SUPERCLUSTER_START % LEXT2_SECTOR_SIZE;

	uint32_t last_sector, last_byte_offset;
	last_sector = LEXT2_SUPERCLUSTER_END / LEXT2_SECTOR_SIZE;
	last_byte_offset = LEXT2_SUPERCLUSTER_END % LEXT2_SECTOR_SIZE;
		
	printf("first sector: %u, first byte offset: %u\n", first_sector, first_byte_offset);
	printf("last sector: %u, last byte offset: %u\n", last_sector, last_byte_offset);
	
	int sb_index = 0;
	for( int sector = first_sector; sector <= last_sector; ++sector) {
		int first_byte=0;
		int last_byte=LEXT2_SECTOR_SIZE;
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
	static uint8_t sector_buffer[LEXT2_SECTOR_SIZE];
	//printf("read_sector sector: %u buffer %llx\n",sector, buffer);
	//printf("read_sector sector*size: %u\n", sector*LEXT2_SECTOR_SIZE);
	int32_t result = LEXT2_SECTOR_SIZE;
	if( last_sector != sector) {
		fseek(e2fs->fs, sector * LEXT2_SECTOR_SIZE, SEEK_SET);
		result = fread(sector_buffer, LEXT2_SECTOR_SIZE, 1, e2fs->fs);
	}
	memcpy(buffer, sector_buffer, LEXT2_SECTOR_SIZE);
	return result;
} 


// le2fs_read_bytes will start reading bytes at block + startoffset and continue 'til length is reached.
// this function will cross block boundries as necessary
int le2fs_read_bytes(le2fs *e2fs, uint32_t start_block, uint32_t start_offset, uint32_t length, void *buffer) {
	uint8_t sector_buffer[LEXT2_SECTOR_SIZE];
	uint32_t sectors_per_block = e2fs->sb.sbf.block_size / LEXT2_SECTOR_SIZE;
	uint32_t sector = start_block * sectors_per_block;
	sector += start_offset / LEXT2_SECTOR_SIZE;
	uint32_t offset = start_offset % LEXT2_SECTOR_SIZE;
	uint32_t buffer_index = 0;
	while(length > 0) {
		int32_t result = le2fs_read_sector(e2fs, sector, sector_buffer);
		if (result <= 0) return result;
		int32_t bytes_to_copy = LEXT2_SECTOR_SIZE;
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
	uint32_t sectors_per_block = e2fs->sb.sbf.block_size / LEXT2_SECTOR_SIZE;
	uint32_t first_sector = block * sectors_per_block;
	for(int count = 0; count < sectors_per_block ; count++) {
		int32_t result = le2fs_read_sector(e2fs, first_sector + count, &buffer[count*LEXT2_SECTOR_SIZE]);
		if(result < 0) {
			//TODO put error handling here
			return result;
		}
	}
	return e2fs->sb.sbf.block_size;	
}

void e2fs_superblock_dump( le2fs *fs) {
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


