#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"
#include "fs.h"
#include "sleeplock.h" 
#include "buf.h"
#define SWAP_START_BLOCK 20000
#define RAID_MODE 5 // Change to 0, 1, or 5 to test different modes
#define NUM_DISKS 4
#define DISK_REGION_SIZE 10000

struct swap_slot {
    int used;
};

struct swap_slot swap_area[SWAP_PAGES];
struct spinlock swap_lock;

void swap_init(void) {
    initlock(&swap_lock, "swap");
    for (int i = 0; i < SWAP_PAGES; i++)
        swap_area[i].used = 0;
}

int swap_alloc(void) {
    acquire(&swap_lock);
    for (int i = 0; i < SWAP_PAGES; i++) {
        if (!swap_area[i].used) {
            swap_area[i].used = 1;
            release(&swap_lock);
            return i;
        }
    }
    release(&swap_lock);
    return -1; // no swap space
}

void swap_free(int slot) {
    acquire(&swap_lock);
    swap_area[slot].used = 0;
    release(&swap_lock);
}
// Calculate the physical data block location
// Calculate the physical data block location
uint get_physical_block(uint logical_block, int *disk_out) {
    uint logical_swap = logical_block - SWAP_START_BLOCK;
    int target_disk;
    uint phys_offset;

    if (RAID_MODE == 0) {
        target_disk = logical_swap % NUM_DISKS;
        phys_offset = logical_swap / NUM_DISKS;
    } else if (RAID_MODE == 1) {
        target_disk = logical_swap % 2; // Primary disk (0 or 1)
        phys_offset = logical_swap / 2;
    } else { // RAID 5
        uint stripe_id = logical_swap / (NUM_DISKS - 1);
        uint parity_disk = stripe_id % NUM_DISKS;
        uint data_index = logical_swap % (NUM_DISKS - 1);
        
        // Skip over the parity disk to place the data
        if (data_index >= parity_disk) {
            target_disk = data_index + 1;
        } else {
            target_disk = data_index;
        }
        phys_offset = stripe_id;
    }

    if (disk_out) *disk_out = target_disk;
    return SWAP_START_BLOCK + (target_disk * DISK_REGION_SIZE) + phys_offset;
}

// Calculate the physical parity block location (For RAID 5)
uint get_parity_block(uint logical_block) {
    uint logical_swap = logical_block - SWAP_START_BLOCK;
    uint stripe_id = logical_swap / (NUM_DISKS - 1);
    int parity_disk = stripe_id % NUM_DISKS;
    return SWAP_START_BLOCK + (parity_disk * DISK_REGION_SIZE) + stripe_id;
}

void swap_write(int slot, char *pa) {
    for(int i = 0; i < 4; i++) {
        uint logical_block = SWAP_START_BLOCK + (slot * 4) + i;
        int target_disk;
        uint phys_block = get_physical_block(logical_block, &target_disk);

        if (RAID_MODE == 0) {
            struct buf *b = bread(1, phys_block);
            memmove(b->data, pa + (i * BSIZE), BSIZE);
            bwrite(b);
            brelse(b);
        } 
        else if (RAID_MODE == 1) {
            // RAID 1: Write to Primary Disk
            struct buf *b1 = bread(1, phys_block);
            memmove(b1->data, pa + (i * BSIZE), BSIZE);
            bwrite(b1);
            brelse(b1);

            // RAID 1: Write to Mirror Disk (Offset by 2 disks)
            uint mirror_disk = target_disk + 2;
            uint phys_mirror = SWAP_START_BLOCK + (mirror_disk * DISK_REGION_SIZE) + ((logical_block - SWAP_START_BLOCK) / 2);
            struct buf *b2 = bread(1, phys_mirror);
            memmove(b2->data, pa + (i * BSIZE), BSIZE);
            bwrite(b2);
            brelse(b2);
        } 
        else if (RAID_MODE == 5) {
            // RAID 5: Read-Modify-Write XOR Parity
            uint parity_block = get_parity_block(logical_block);

            // Fetch old data and old parity blocks (THIS is the line that was missing!)
            struct buf *b_old_data = bread(1, phys_block);
            struct buf *b_parity = bread(1, parity_block);

            // POINT directly to the memory instead of copying it to the stack!
            char *new_data_ptr = pa + (i * BSIZE);

            // The Math: new_parity = old_data XOR new_data XOR old_parity
            for(int j = 0; j < BSIZE; j++) {
                b_parity->data[j] = b_old_data->data[j] ^ new_data_ptr[j] ^ b_parity->data[j];
            }

            // Write the new data to the old data buffer
            memmove(b_old_data->data, new_data_ptr, BSIZE);

            // Write and release data block
            bwrite(b_old_data);
            brelse(b_old_data);

            // Write and release parity block
            bwrite(b_parity);
            brelse(b_parity);
        }
    }
}
void swap_read(int slot, char *pa) {
    for(int i = 0; i < 4; i++) {
        uint logical_block = SWAP_START_BLOCK + (slot * 4) + i;
        uint phys_block = get_physical_block(logical_block, 0);

        // Read the primary data block
        struct buf *b = bread(1, phys_block);
        memmove(pa + (i * BSIZE), b->data, BSIZE);
        brelse(b);
    }
}