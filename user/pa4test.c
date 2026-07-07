#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define PGSIZE 4096
#define ALLOC_PAGES 1500 // Adjust based on your xv6 RAM size to force eviction

 char *mem[ALLOC_PAGES];
int main(int argc, char *argv[]) {
    printf("Starting PA4 Test: Disk-Backed Swap & Scheduling\n");

    // Test 1: Set Scheduling Policy to FCFS (0)
    printf("Setting disk policy to FCFS...\n");
    if (setdisksched(0) < 0) {
        printf("Failed to set disk policy.\n");
    }

    // Test 2: Trigger Swapping [cite: 131]
    printf("Allocating memory to trigger page faults and swap-outs...\n");
   
    
    for(int i = 0; i < ALLOC_PAGES; i++) {
        mem[i] = malloc(PGSIZE);
        if(mem[i] == 0) {
            printf("Malloc failed at page %d\n", i);
            break;
        }
        // Write to memory to ensure physical pages are actually mapped
        for(int j = 0; j < PGSIZE; j+= 1024) {
            mem[i][j] = 'A' + (i % 26);
        }
        printf("Allocated and wrote to page %d\n", i);
    }

    // Read back to trigger swap-ins [cite: 134]
    printf("Reading memory back to trigger swap-ins...\n");
    for(int i = 0; i < ALLOC_PAGES; i++) {
        if(mem[i] && mem[i][0] != ('A' + (i % 26))) {
            printf("Data corruption detected on page %d!\n", i);
        }
    }
    
    // Test 3: Switch to SSTF and repeat
    printf("Setting disk policy to SSTF (1)...\n");
    setdisksched(1);
    
    // Trigger more disk IO
    for(int i = 0; i < ALLOC_PAGES; i++) {
        if(mem[i]) {
            mem[i][100] = 'Z'; 
        }
    }

    printf("PA4 Tests Complete. Fetching final stats...\n");

    struct diskinfo di;
    // getpid() gets the ID of this current program
    if(getdiskinfo(getpid(), &di) == 0) {
        printf("\n=== Final PA4 Disk Statistics ===\n");
        printf("Total Disk Reads     : %d\n", di.disk_reads);
        printf("Total Disk Writes    : %d\n", di.disk_writes);
        
        uint avg_latency = 0;
        if(di.disk_requests > 0) {
            avg_latency = di.total_disk_latency / di.disk_requests;
        }
        
        printf("Total Disk Requests  : %d\n", di.disk_requests);
        printf("Average Disk Latency : %d\n", avg_latency);
        printf("=================================\n\n");
    } else {
        printf("Failed to get disk stats.\n");
    }

    exit(0);
}
