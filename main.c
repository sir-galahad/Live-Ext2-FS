#include "le2.h"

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


