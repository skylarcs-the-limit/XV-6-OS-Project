/*
 * Comprehensive test suite for the getmlfqinfo() system call.
 * Validates tick tracking, syscall counting, memory protection,
 * zombie reads, and concurrency safety using isolated child processes.
 */

#include "kernel/types.h"
#include "user/user.h"

// Test Case 1: Error Handling (Invalid PID)
void invalid_pid_test() {
    // This test ensures that getmlfqinfo properly returns -1 when given a PID that does not exist.
    printf("TEST CASE 1 : Invalid PID Error Handling\n");
    int pid = fork();
    if (pid == 0) {
        struct mlfqinfo info;
        int result = getmlfqinfo(99999, &info); // Fake PID

        if (result != -1) {
            printf("CASE 1 (FAILURE) - Expected -1 for invalid PID, got %d\n", result);
            exit(1);
        } else {
            printf("CASE 1 (SUCCESS) - Correctly rejected invalid PID.\n");
            exit(0);
        }
    } else { wait(0); }
}

// Test Case 2: CPU-Bound Demotion Tracking
void cpu_bound_test() {
    printf("TEST CASE 2 : CPU-Bound Tick Array Tracking\n");
    int pid = fork();
    if (pid == 0) {
        // Force demotion to at least Level 2
        for (volatile int i = 0; i < 500000000; i++) {}

        struct mlfqinfo info;
        if (getmlfqinfo(getpid(), &info) < 0) {
            printf("CASE 2 (FAILURE) - getmlfqinfo returned -1 for own PID.\n");
            exit(1);
        }

        if (info.level == 3 && info.times_scheduled == 4) {
            printf("CASE 2 (SUCCESS) - Level: %d, Ticks[0]: %d, Ticks[1]: %d, Ticks[2]: %d, Ticks[3]: %d\n", info.level, info.ticks[0], info.ticks[1], info.ticks[2], info.ticks[3]);
            exit(0);
        } else {
            printf("CASE 2 (FAILURE) - Tick array not populating correctly.\n");
            exit(1);
        }
    } else { wait(0); }
}

// Test Case 3: Interactive Process Tracking
void interactive_test() {
    printf("TEST CASE 3 : Interactive Syscall Tracking\n");
    int pid = fork();
    if (pid == 0) {
        for (int i = 0; i < 10000; i++) {
            getpid(); // Spam cheap syscalls
        }

        struct mlfqinfo info;
        getmlfqinfo(getpid(), &info);

        if (info.level == 0 && info.total_syscalls >= 10000 && info.ticks[1] == 0) {
            printf("CASE 3 (SUCCESS) - Retained Level 0. Total Syscalls: %d\n", info.total_syscalls);
            exit(0);
        } else {
            printf("CASE 3 (FAILURE) - Level: %d, Syscalls: %d, Ticks[1]: %d\n", info.level, info.total_syscalls, info.ticks[1]);
            exit(1);
        }
    } else { wait(0); }
}

// Test Case 4: Zombie Process Statistics
void zombie_test() {
    printf("TEST CASE 4 : Zombie Process Stat Retrieval\n");
    int pid = fork();
    if (pid == 0) {
        int child_pid = fork();
        if (child_pid == 0) {
            getpid(); // Do one syscall
            exit(0);  // Become a ZOMBIE
        } else {
            pause(10); // Sleep briefly to ensure child is fully a ZOMBIE

            struct mlfqinfo info;
            int result = getmlfqinfo(child_pid, &info);

            if (result == 0 && info.total_syscalls > 0) {
                printf("CASE 4 (SUCCESS) - Successfully read ZOMBIE stats. Syscalls: %d\n", info.total_syscalls);
                wait(0); // Clean up zombie
                exit(0);
            } else {
                printf("CASE 4 (FAILURE) - Failed to read ZOMBIE process or stats were 0.\n");
                wait(0);
                exit(1);
            }
        }
    } else { wait(0); }
}

// Test Case 5: Mixed Workload / Boost Catch
void mixed_boost_test() {
    printf("TEST CASE 5 : Mixed Workload & Global Boost Tick Catch\n");
    int pid = fork();
    if (pid == 0) {
        // Demote
        for (volatile int i = 0; i < 500000000; i++) {}
        // Sleep to catch the 128-tick global boost
        pause(130);
        // Demote again
        for (volatile int i = 0; i < 500000000; i++) {}

        struct mlfqinfo info;
        getmlfqinfo(getpid(), &info);

        // If boosted properly, it should have been given Level 0 quanta multiple times
        if (info.ticks[0] >= 4) {
            printf("CASE 5 (SUCCESS) - Ticks[0] correctly accumulated across boosts: %d\n", info.ticks[0]);
            exit(0);
        } else {
            printf("CASE 5 (FAILURE) - Ticks[0] did not accumulate correctly: %d\n", info.ticks[0]);
            exit(1);
        }
    } else { wait(0); }
}

// Test Case 6: "Bad Pointer" Memory Protection Test
void bad_pointer_test() {
    printf("TEST CASE 6 : Bad Pointer Memory Protection\n");
    int pid = fork();
    if (pid == 0) {
        // Pass a completely invalid memory address (null pointer)
        int result = getmlfqinfo(getpid(), (struct mlfqinfo *)0);

        if (result == -1) {
            printf("CASE 6 (SUCCESS) - copyout safely caught the bad pointer and returned -1.\n");
            exit(0);
        } else {
            printf("CASE 6 (FAILURE) - Kernel blindly trusted bad pointer. Expected -1, got %d\n", result);
            exit(1);
        }
    } else { wait(0); }
}

// Test Case 7: Non-Child / Sibling Visibility Test
void init_visibility_test() {
    printf("TEST CASE 7 : Init Process Visibility (PID 1)\n");
    int pid = fork();
    if (pid == 0) {
        struct mlfqinfo info;
        int result = getmlfqinfo(1, &info); // Query the 'init' process

        if (result == 0 && info.times_scheduled > 0) {
            printf("CASE 7 (SUCCESS) - Successfully read init stats without failing.\n");
            exit(0);
        } else {
            printf("CASE 7 (FAILURE) - Failed to read PID 1, or times_scheduled was 0.\n");
            exit(1);
        }
    } else { wait(0); }
}

// Test Case 8: Concurrency Stress Test
void concurrency_test() {
    printf("TEST CASE 8 : Concurrency & Lock Stress Test\n");
    int pid = fork();
    if (pid == 0) {
        // Child 1 acts as a massive CPU hog
        for (volatile int i = 0; i < 1500000000; i++) {}
        exit(0);
    } else {
        // Parent relentlessly spams the system call to read the child's stats
        // If locking in trap.c and proc.c is wrong, this will panic the kernel.
        struct mlfqinfo info;
        int success_count = 0;

        for (int i = 0; i < 5000; i++) {
            if (getmlfqinfo(pid, &info) == 0) {
                success_count++;
            }
        }

        wait(0); // Wait for the hog to naturally finish

        if (success_count == 5000) {
            printf("CASE 8 (SUCCESS) - Survived 5000 concurrent reads without panicking.\n");
        } else {
            printf("CASE 8 (FAILURE) - Could not successfully read concurrent stats.\n");
        }
    }
}

int main(void) {
    printf("Starting getmlfqinfo() system call tests...\n\n");

    invalid_pid_test();
    cpu_bound_test();
    interactive_test();
    zombie_test();
    mixed_boost_test();
    bad_pointer_test();
    init_visibility_test();
    concurrency_test();

    printf("\nAll getmlfqinfo() tests completed.\n");
    exit(0);
}