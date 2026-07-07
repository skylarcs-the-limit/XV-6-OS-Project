/*
 * Test program for the getppid() system call.
 * Tests parent-child relationships, grandchild scenarios, orphan processes,
 * and concurrent parent PID access.
 */

#include "kernel/types.h"
#include "user/user.h"

// Test basic parent-child relationship
void elementary_test() {

    printf("TEST CASE 1 : Elementary Parent Check\n");

    // Save current process PID - this will be the parent PID for the child
    int actual_ppid = getpid();
    int pid = fork();

    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS
        // Get parent PID using getppid()
        int ppid = getppid();

        // Verify child's parent PID matches the saved parent PID
        if (ppid != actual_ppid) {
            printf("CASE 1 (FAILURE) - Parent PID mismatch. Expected: %d, Got: %d\n", actual_ppid, ppid);
            exit(1);
        } else {
            printf("CASE 1 (SUCCESS) - Parent PID matches expected value: %d\n", actual_ppid);
        }

        exit(0);

    } else {
        // PARENT PROCESS
        wait(0); // Wait for child to finish
    }

}

// Test three-generation process hierarchy (parent -> child -> grandchild)
void grandchild_test() {

    printf("TEST CASE 2 : Grandchild Parent Check\n");

    // X is the original parent process
    int pid_x = getpid();
    int pid_y = fork();

    if (pid_y < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid_y == 0) {
        // CHILD PROCESS (Y)
        // Save Y's PID - this will be the grandchild's parent
        int actual_pid_y = getpid();
        int pid_z = fork();

        if (pid_z < 0) {
            printf("Error: fork failed\n");
            exit(1);
        }

        if (pid_z == 0) {
            // GRANDCHILD PROCESS (Z)
            // Z's parent should be Y
            int ppid = getppid();

            if (ppid != actual_pid_y) {
                printf("CASE 2A (FAILURE) - Grandchild Parent PID mismatch. Expected: %d, Got: %d\n", actual_pid_y, ppid);
                exit(1);
            } else {
                printf("CASE 2A (SUCCESS) - Grandchild Parent PID matches expected value: %d\n", actual_pid_y);
            }

            exit(0);

        } else {
            // CHILD PROCESS (Y)
            wait(0); // Wait for grandchild to finish

            // Y's parent should still be X
            int ppid = getppid();

            if (ppid != pid_x) {
                printf("CASE 2B (FAILURE) - Child Parent PID mismatch. Expected: %d, Got: %d\n", pid_x, ppid);
                exit(1);
            } else {
                printf("CASE 2B (SUCCESS) - Child Parent PID matches expected value: %d\n", pid_x);
            }

            exit(0);
        }

    } else {
        // PARENT PROCESS (X)
        wait(0); // Wait for child to finish
    }

}

// Test orphan process - when parent exits before child, child is adopted by init (PID 1)
void orphan_test() {

    printf("TEST CASE 3 : Orphan Process Parent Check\n");

    int pid_a = fork();

    if (pid_a < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid_a == 0) {
        // CHILD PROCESS
        // Create a grandchild that will become orphaned
        int pid_b = fork();

        if (pid_b < 0) {
            printf("Error: fork failed\n");
            exit(1);
        }

        if (pid_b == 0) {
            // ORPHAN PROCESS
            pause(10); // Sleep to ensure parent exits first

            // After parent exits, this process should be reparented to init (PID 1)
            int ppid = getppid();

            if (ppid != 1) {
                printf("CASE 3 (FAILURE) - Orphan Parent PID mismatch. Expected: 1, Got: %d\n", ppid);
                exit(1);
            } else {
                printf("CASE 3 (SUCCESS) - Orphan Parent PID is init process: %d\n", ppid);
            }

            exit(0);

        } else {
            // CHILD PROCESS
            exit(0); // Exit immediately to orphan the child
        }

    } else {
        // PARENT PROCESS
        wait(0); // Wait for child to finish
        pause(15); // Sleep to allow orphan process to complete (printing)
    }

}

// Test concurrent access to parent PID from multiple child processes
void concurrency_test() {

    printf("TEST CASE 4 : Concurrency Test with Multiple Processes\n");

    int num_processes = 5;

    // Save parent PID for verification
    int actual_ppid = getpid();

    // Fork multiple child processes
    for(int i = 0; i < num_processes; i++) {
        int pid = fork();

        if (pid < 0) {
            printf("Error: fork failed\n");
            exit(1);
        }

        if (pid == 0) {
            // CHILD PROCESS
            // Repeatedly check parent PID to ensure consistency
            for(int j = 0; j < 5; j++) {
                if(getppid() != actual_ppid) {
                    printf("CASE 4 (FAILURE) - Process %d Parent PID mismatch during iteration %d. Expected: %d, Got: %d\n", i, j, actual_ppid, getppid());
                    exit(1);
                }
            }
            exit(0);
        }
    }

    // PARENT PROCESS - Cleanup
    // Wait for all child processes to complete
    for (int i = 0; i < num_processes; i++) {
        wait(0); // Wait for all child processes to finish
    }

    printf("CASE 4 (SUCCESS) - All processes maintained correct Parent PID under concurrency.\n");

}

int main(void) {

    printf("Calling getppid system call from user program...\n");
    
    // Run all test cases
    elementary_test();
    grandchild_test();
    orphan_test();
    concurrency_test();

    exit(0);

}