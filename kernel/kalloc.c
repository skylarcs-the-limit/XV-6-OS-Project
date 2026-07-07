// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.
#define PTE_A (1L << 6) // RISC-V Hardware Accessed Bit
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"
#include "swap.h"   // for swap slot index type
#include "proc.h"

struct frame_entry {
    int       in_use;       // is this frame occupied?
    struct proc *owner;     // which process owns it
    uint64    va;        // virtual address it maps
    uint64 pa;           // Physical address it maps
    int       ref_bit;      // Clock algorithm reference bit
    int       swap_slot;
      // where it's swapped (-1 = not swapped)
};




struct frame_entry frame_table[MAX_PHYS_FRAMES];
struct spinlock    frame_lock;
int                clock_hand = 0;   // Clock algorithm pointer
int                frame_count = 0;  // how many frames currently used
void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

void kinit() {
    initlock(&kmem.lock, "kmem");
    initlock(&frame_lock, "frametable");
    for (int i = 0; i < MAX_PHYS_FRAMES; i++) {
        frame_table[i].in_use   = 0;
        frame_table[i].owner    = 0;
        frame_table[i].ref_bit  = 0;
        frame_table[i].swap_slot = -1;
    }
    freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)

void kfree(void *pa) {
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // NEW: Remove from frame table so frame_count decrements
  frame_unregister((uint64)pa);

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}
void *
kalloc(void)
{
  struct run *r;

  acquire(&frame_lock);
  // Check if we've hit the artificial 50-frame limit
  if(frame_count >= MAX_PHYS_FRAMES) {
    release(&frame_lock); // Release to avoid deadlocks in evict_page
    
    // This is the "Magic Fix": Force an eviction to free up a physical frame
    uint64 pa = evict_page(); 
    if(pa == 0) return 0;     // Truly out of memory and swap
    
    memset((void*)pa, 0, PGSIZE); 
    return (void*)pa;
  }
  release(&frame_lock);

  // Normal path: if we still have one of our 50 frames left
  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if(r)
    memset((char*)r, 5, PGSIZE);
  return (void*)r;
}
// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void frame_register(uint64 pa, struct proc *p, uint64 va) {
    acquire(&frame_lock);
    for (int i = 0; i < MAX_PHYS_FRAMES; i++) {
        if (!frame_table[i].in_use) {
            frame_table[i].in_use  = 1;
            frame_table[i].pa      = pa;
            frame_table[i].owner   = p;
            frame_table[i].va      = va;
            frame_table[i].ref_bit = 1;
            frame_table[i].swap_slot = -1;
            frame_count++;             // <-- must be here
            release(&frame_lock);
            return;
        }
    }
    release(&frame_lock);
}
// Find frame table index for a given physical address
int pa_to_frame(uint64 pa) {
    // frames are indexed by physical page number relative to base
    // you need to map pa -> index; simplest approach:
    for (int i = 0; i < MAX_PHYS_FRAMES; i++) {
        if (frame_table[i].in_use &&
            /* store pa in frame_entry too, add field uint64 pa */ 
            frame_table[i].pa == pa)
            return i;
    }
    return -1;
}

// Called when a page is successfully allocated to a process


void frame_unregister(uint64 pa) {
    acquire(&frame_lock);
    for (int i = 0; i < MAX_PHYS_FRAMES; i++) {
        if (frame_table[i].pa == pa) {
            frame_table[i].in_use = 0;
            frame_count--;
            release(&frame_lock);
            return;
        }
    }
    release(&frame_lock);
}

// Returns frame index of evicted page, with its pa ready to reuse
// Call this when kalloc() fails (memory full)


int clock_evict(void) {
    acquire(&frame_lock);
    int scanned = 0;
    int ignore_priority = 0; // NEW: Override if we get stuck

    // INCREASE limit to 4 to allow override sweeps
    while (scanned < 4 * MAX_PHYS_FRAMES) { 
        int i = clock_hand % MAX_PHYS_FRAMES;
        clock_hand = (clock_hand + 1) % MAX_PHYS_FRAMES;

        if (frame_table[i].in_use != 1) { scanned++; continue; } 

        struct proc *p = frame_table[i].owner;
        
        // Sync hardware accessed bit
        pte_t *pte = walk(p->pagetable, frame_table[i].va, 0);
        if (pte && (*pte & PTE_A)) {
            *pte &= ~PTE_A; 
            frame_table[i].ref_bit = 1;
        }

        // NEW: If we've done 2 full loops, physical memory is completely gridlocked.
        // We must drop priority protections to survive.
        if (scanned >= 2 * MAX_PHYS_FRAMES) {
            ignore_priority = 1; 
        }

        // SC-MLFQ Priority Logic (from PA2) - Now respects the override
        if (!ignore_priority && p && p->queue_level == 0 && frame_table[i].ref_bit == 0) {
            frame_table[i].ref_bit = 1;
            scanned++;
            continue;
        }

        if (frame_table[i].ref_bit == 1) {
            frame_table[i].ref_bit = 0;
            scanned++;
            continue;
        }

        // Victim found
        frame_table[i].in_use = 2; // Lock for eviction
        release(&frame_lock);
        return i;
    }

    release(&frame_lock);
    return -1; 
}