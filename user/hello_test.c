/*
 * Test program for the hello() system call.
 * Tests basic functionality and concurrent execution.
 */

#include "kernel/types.h"
#include "user/user.h"

// Test basic hello system call functionality
void elementary_test() {
    
    printf("TEST CASE 1 : Hello System Call\n");

    // Call the hello system call
    int ret = hello();

    // Verify that hello returns 0 (success)
    if (ret != 0) {
        printf("CASE 1 (FAILURE) - hello system call returned %d, expected 0\n", ret);
        exit(1);
    } else {
        printf("CASE 1 (SUCCESS) - hello system call executed successfully\n");
    }

}

// Test hello system call with multiple concurrent processes
void concurrency_test() {

    printf("TEST CASE 2 : Concurrency Test with Multiple Processes\n");

    int num_processes = 5;

    // Fork multiple child processes
    for(int i = 0; i < num_processes; i++) {
        int pid = fork();

        if (pid < 0) {
            // Fork failed
            printf("Error: fork failed\n");
            exit(1);
        }

        if (pid == 0) {
            // CHILD PROCESS
            // Each child calls hello() system call
            hello();
            exit(0);
        }
        // Parent continues to fork more children
    }

    // PARENT PROCESS - Cleanup
    for (int i = 0; i < num_processes; i++) {
        wait(0); // Wait for all child processes to finish
    }

    printf("CASE 2 (SUCCESS) - All processes executed hello system call under concurrency.\n");

}

int main(void) {

    // Run all test cases
    elementary_test();
    concurrency_test();

    exit(0);

}