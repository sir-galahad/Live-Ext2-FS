#include "e2fs.h"
#include <string.h>
#include <alloca.h>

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


