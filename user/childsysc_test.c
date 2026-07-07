/*
 * Test program for the getchildsyscount() system call.
 * Tests retrieving syscall count for child processes by PID.
 * Validates correct counting, zombie handling, error cases, and concurrent access.
 */

#include "kernel/types.h"
#include "user/user.h"

// Test basic functionality - parent retrieves child's syscall count
void elementary_test() {
    
    printf("TEST CASE 1 : Child Syscall Count Check\n");

    int pid = fork();

    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS

        // Make some dummy syscalls that will be counted
        getpid();
        getpid();
        getpid();

        // Check own syscall count for verification
        int internal_syscount = getsyscount();

        pause(10); // Sleep to ensure child is still alive when parent calls getchildsyscount but printf syscalls are not counted because they happen after getchildsyscount in parent

        printf("Child: Internal Syscall Count before sleep: %d\n", internal_syscount);

        exit(0);

    } else {
        // PARENT PROCESS

        pause(5); // Sleep to allow child to make some syscalls before parent calls getchildsyscount, and we sleep for less time so as to not count the printf syscalls in getchildsyscount

        // Retrieve child's syscall count from parent
        int syscount = getchildsyscount(pid);

        if (syscount != 5) { // The child should have made 4 syscalls (3 getpid + 1 getsyscount + 1 pause)
            printf("CASE 1 (FAILURE) - Expected child system call count to be 5, got %d\n", syscount);
        } else {
            printf("CASE 1 (SUCCESS) - Child system call count is correct: %d\n", syscount);
        }

        wait(0); // Wait for child to finish

    }

}

// Test zombie children - can still read count, but returns -1 after cleanup
void zombie_children_test() {

    printf("TEST CASE 2 : Zombie Children Syscall Count Check\n");

    int pid = fork();

    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS
        exit(0); // Exit immediately to become a zombie
    } else {
        // PARENT PROCESS
        pause(5); // Sleep to allow child to exit and become a zombie

        // Can still read zombie child's syscall count
        int syscount = getchildsyscount(pid);

        if (syscount != 1) { // The child should have made only 1 syscall (exit)
            printf("CASE 2A (FAILURE) - Expected child system call count to be 1, got %d\n", syscount);
        } else {
            printf("CASE 2A (SUCCESS) - Child system call count is correct for zombie child: %d\n", syscount);
        }

        wait(0); // Wait for child to finish and clean up zombie

        if (getchildsyscount(pid) != -1) { // After the child is cleaned up, getchildsyscount should return -1
            printf("CASE 2B (FAILURE) - Expected getchildsyscount to return -1 for cleaned up child, got %d\n", getchildsyscount(pid));
        } else {
            printf("CASE 2B (SUCCESS) - getchildsyscount correctly returns -1 for cleaned up child.\n");
        }

    }

}

// Test error cases - invalid PID and non-child process
void error_test() {

    printf("TEST CASE 3 : Invalid PID & Init Syscall Count Check\n");

    int invalid_pid = 9999; // Assuming this PID does not exist

    int syscount = getchildsyscount(invalid_pid);

    if (syscount != -1) { // getchildsyscount should return -1 for invalid PID
        printf("CASE 3A (FAILURE) - Expected getchildsyscount to return -1 for invalid PID, got %d\n", syscount);
    } else {
        printf("CASE 3A (SUCCESS) - getchildsyscount correctly returns -1 for invalid PID.\n");
    }

    syscount = getchildsyscount(1); // PID 1 is the init process, which should not be a child of any process

    if (syscount != -1) { // getchildsyscount should return -1 for init process
        printf("CASE 3B (FAILURE) - Expected getchildsyscount to return -1 for init process, got %d\n", syscount);
    } else {
        printf("CASE 3B (SUCCESS) - getchildsyscount correctly returns -1 for init process.\n");
    }

}

// Test concurrent access to child's syscall counter while child is actively making syscalls
void concurrency_test() {

    printf("TEST CASE 4 : Concurrency Test with Multiple Children\n");

    int pid = fork();

    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS
        // Continuously make syscalls to stress-test concurrent access
        while(1) {
            getpid();
        }

    } else {
        // PARENT PROCESS

        int initial_count = -1;
        int num_checks = 10000;

        // Repeatedly check child's syscall count while child is running
        for (int i = 0; i < num_checks; i++) {
            int syscount = getchildsyscount(pid);
            // Child should always be accessible
            if (syscount <= -1) {
                printf("CASE 4A (FAILURE) - Child process disappeared during concurrency test at check %d\n", i + 1);
                exit(1);
            }
            // Count should never decrease (only increase as child makes more syscalls)
            if (initial_count == -1) {
                initial_count = syscount;
            } else if (syscount < initial_count) {
                printf("CASE 4B (FAILURE) - Child system call count decreased during concurrency test at check %d. Initial: %d, Current: %d\n", i + 1, initial_count, syscount);
                exit(1);
            }

            initial_count = syscount;
        }

        // Display final count
        printf("Total syscalls done : %d\n", getchildsyscount(pid));
        kill(pid);  // Terminate the busy child
        wait(0);    // Clean up

        printf("CASE 4 (SUCCESS) - Concurrency test completed successfully.\n");

    }

}

int main(void) {

    // Run all test cases
    elementary_test();
    zombie_children_test();
    error_test();
    concurrency_test();

    exit(0);

}