#ifndef SWAP_H
#define SWAP_H

#include "types.h"

#define SWAP_PAGES 2048
#define PAGE_SIZE  4096

// One swap slot = one page worth of bytes
struct swap_slot {
    int used;                  // 0 = free, 1 = occupied
    char data[PAGE_SIZE];      // the actual page contents
};

extern struct swap_slot swap_area[SWAP_PAGES];

int  swap_alloc(void);         // returns slot index, or -1
void swap_free(int slot);
void swap_write(int slot, char *page);
void swap_read(int slot, char *page);

#endif