#include"bitmap.h"

bitmap *bitmap_new(uint32_t size) {
	bitmap *bm = malloc(sizeof(bitmap));
	if( bm == NULL ) {
		return NULL;
	}
	bm->size = size;

	uint32_t bit_clusters = size / 64;
	bit_clusters += !!(size % 64);
	bm->bit_clusters = bit_clusters;

	bm->map = malloc(bit_clusters * 8 );
	if( bm->map == NULL) {
		free(bm);
		bm = NULL;
	}
	return bm;
}

void bitmap_delete(bitmap *bm) {
	free(bm->map);
	free(bm);
}

int bitmap_set(bitmap *bm, uint32_t bit_number, uint32_t value) {

	if( bit_number >= bm->size ) {
		return -1;
	}
	
	int32_t bit_cluster = bit_number / 64;
	uint64_t bit = bit_positions[bit_number % 64];

	if(value) {
		bm->map[bit_cluster] |= bit;
	} else {
		bm->map[bit_cluster] &= ~bit;
	}

	return 1;
}

int bitmap_get(bitmap *bm, uint32_t bit_number) {
	
	if( bit_number >= bm->size ) {
		return -1;
	}

	int32_t bit_cluster = bit_number / 64;
	uint64_t bit = bit_positions[bit_number % 64];
	return (int) !!(bm->map[bit_cluster] & bit);
}

void bitmap_clearall(bitmap *bm) {
	for( uint32_t i = 0; i < bm->bit_clusters; i++ ) {
		bm->map[i] = 0;
	}
}

void bitmap_printall(bitmap *bm) {
	for( uint32_t i = 0; i < bm->size; i++ ) {
		if ( !(i % 64) ) {
			printf("\n%08d: ", i/64);
		}
		printf("%d", bitmap_get(bm, i));
	}
	printf("\n");
}

void bitmap_load(bitmap *bm, void *buffer) {
	uint32_t bytecount = bm->size / 8;
	bytecount += !!(bm->size % 8);
	printf("byte count%d\n", bytecount);
	memcpy(bm->map, buffer, bytecount);
}

