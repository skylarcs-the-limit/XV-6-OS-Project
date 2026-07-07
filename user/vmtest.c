#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// Copy the vmstats struct definition here
struct vmstats {
    int page_faults;
    int pages_evicted;
    int pages_swapped_in;
    int pages_swapped_out;
    int resident_pages;
};

#define PGSIZE 4096

void print_stats(int pid) {
    struct vmstats vs;
    if (getvmstats(pid, &vs) < 0) {
        printf("getvmstats failed\n");
        return;
    }
    printf("  page_faults:      %d\n", vs.page_faults);
    printf("  pages_evicted:    %d\n", vs.pages_evicted);
    printf("  pages_swapped_out:%d\n", vs.pages_swapped_out);
    printf("  pages_swapped_in: %d\n", vs.pages_swapped_in);
    printf("  resident_pages:   %d\n", vs.resident_pages);
}

int main() {
    int pid = getpid();
    printf("=== VM Test ===\n");
    printf("PID: %d\n\n", pid);

    // --- Test 1: Basic page faults ---
    printf("Test 1: Allocate and touch 2MB\n");
    int sz = 2 * 1024 * 1024;  // 2MB
    char *mem = sbrk(sz);
    if (mem == (char*)-1) {
        printf("sbrk failed\n");
        exit(1);
    }

    // Touch every page sequentially — triggers page faults
    for (int i = 0; i < sz; i += PGSIZE)
        mem[i] = (char)(i & 0xFF);

    printf("After touching 2MB:\n");
    print_stats(pid);

    // --- Test 2: Force eviction by allocating more ---
    printf("\nTest 2: Allocate another 2MB to force evictions\n");
    char *mem2 = sbrk(sz);
    if (mem2 == (char*)-1) {
        printf("sbrk failed\n");
        exit(1);
    }

    for (int i = 0; i < sz; i += PGSIZE)
        mem2[i] = (char)(i & 0xFF);

    printf("After touching second 2MB:\n");
    print_stats(pid);

    // --- Test 3: Re-access first region (triggers swap-in) ---
    printf("\nTest 3: Re-access first region (forces swap-in)\n");
    int errors = 0;
    for (int i = 0; i < sz; i += PGSIZE) {
        if (mem[i] != (char)(i & 0xFF))
            errors++;
    }

    printf("After re-accessing first region:\n");
    print_stats(pid);
    if (errors == 0)
        printf("  Data integrity: PASS (no corruption)\n");
    else
        printf("  Data integrity: FAIL (%d pages corrupted)\n", errors);

    // --- Test 4: Fork to test priority-aware eviction ---
    printf("\nTest 4: Fork child (lower priority should lose pages first)\n");
    int child = fork();
    if (child == 0) {
        // Child process
        int cpid = getpid();
        char *cmem = sbrk(sz);
        for (int i = 0; i < sz; i += PGSIZE)
            cmem[i] = 1;
        printf("Child (pid=%d) stats:\n", cpid);
        print_stats(cpid);
        exit(0);
    } else {
        // Parent waits
        wait(0);
        printf("Parent (pid=%d) stats after child exits:\n", pid);
        print_stats(pid);
    }

    printf("\n=== VM Test Complete ===\n");
    exit(0);
}