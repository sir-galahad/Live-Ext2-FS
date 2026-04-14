#include"bitmap.h"

int main(int argc, char **argv) {
	// test bitmap creation
	int result = 0;
	bitmap *bm = bitmap_new(64*64);
	if ( bm == NULL ) {
		fprintf(stderr,"failed to allocate bitmap");
		result = 1;
	}
	// test set/get 1
	bitmap_set(bm,56,1);
	if ( !bitmap_get(bm,56) ) {
		fprintf(stderr, "set/get test1 failed\n");
		result = 1;
	}
	
	// test set/get 2
	bitmap_set(bm,56,0);
	if ( bitmap_get(bm,56) ) {
		fprintf(stderr, "set/get test2 failed\n");
		result = 1;
	}

	// test set/get 3 (just incase the bit in test 1 happened to be set in the first place) 
	bitmap_set(bm,56,1);
	if ( !bitmap_get(bm,56) ) {
		fprintf(stderr, "set/get test3 failed\n");
		result = 1;
	}
	
	// test load
	bitmap_load(bm, bit_positions);
	if(!bitmap_get(bm,65) || bitmap_get(bm,66)) {
		fprintf(stderr, "bitmap_load test failed");
		result = 1;
	}
	// we know this was set at the end of get/set test 3
	// load should have overwritten it with a 0	
	if(bitmap_get(bm,56)) {
		fprintf(stderr, "bitmap_load test failed");
		result = 1;
	}

	// test clearall
	bitmap_clearall(bm);
	if(bitmap_get(bm,0) || bitmap_get(bm, 64*64 -1)) {
		fprintf(stderr, "bitmap_clearall test failed");
		result = 1;
	}
	
	//bitmap_printall(bm);

	bitmap_delete(bm);
	return 0;
}
