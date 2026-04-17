#ifndef LIVEE2FS_DIRECTORY

#define LIVEE2FS_DIRECTROY

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

typedef struct __attribute__((packed)) _directory_entry {
	uint32_t inode;
	uint16_t this_entry_size;
	uint8_t  name_length_low8;
	uint8_t  name_length_high8;	
	uint8_t  name[0x10000]; // i'll probably never encounter a name this big, but i guess it's possible
} directory_entry;

int le2fs_directory_get_entry(
		le2fs *fs, 
		uint32_t block, 
		uint32_t offset, 
		directory_entry *dir_ent);

void le2fs_directory_dump(le2fs *fs, inode *node); 
#endif
