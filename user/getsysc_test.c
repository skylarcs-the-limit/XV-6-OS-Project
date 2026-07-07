/*
 * Test program for the getsyscount() system call.
 * Tests that the system call counter correctly tracks all system calls
 * made by a process, including successful calls, failed calls, and
 * behavior across fork().
 */

#include "kernel/types.h"
#include "user/user.h"

// Test basic syscall counting with repeated identical calls
void elementary_test() {
    
    printf("TEST CASE 1 : Elementary Syscall Count Check\n");

    // Get baseline syscall count
    int initial_syscount = getsyscount();
    
    // Make syscalls to increase count
    getpid();
    getpid();
    getpid();
    getpid();
    getpid();

    // Check if count increased correctly
    int next_syscount = getsyscount();

    if (next_syscount != initial_syscount + 6) { // +6 because we made six syscalls (5 getpid + 1 getsyscount)
        printf("CASE 1 (FAILURE) - Expected system call count to increase by 6. Initial: %d, Next: %d\n", initial_syscount, next_syscount);
        exit(1);
    } else {
        printf("CASE 1 (SUCCESS) - System call count increased by 6. Initial: %d, Next: %d\n", initial_syscount, next_syscount);
    }

}

// Test that different types of system calls are all counted
void different_syscalls_test() {
    
    printf("TEST CASE 2 : Different System Calls Count Check\n");

    int initial_syscount = getsyscount();
    
    // Make different syscalls to increase count
    getpid();
    getppid();
    getnumchild();
    uptime();
    sbrk(0);

    int next_syscount = getsyscount();

    if (next_syscount != initial_syscount + 6) { // +6 because we made six syscalls (5 different + 1 getsyscount)
        printf("CASE 2 (FAILURE) - Expected system call count to increase by 6. Initial: %d, Next: %d\n", initial_syscount, next_syscount);
        exit(1);
    } else {
        printf("CASE 2 (SUCCESS) - System call count increased by 6. Initial: %d, Next: %d\n", initial_syscount, next_syscount);
    }

}

// Test that child process starts with syscall count of 0 (counter is not inherited)
void fork_test() {

    printf("TEST CASE 3 : Fork System Call Count Check\n");

    int initial_syscount = getsyscount();
    
    int pid = fork();

    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS
        // Child should start with counter reset to 0
        int child_syscount = getsyscount();
        if (child_syscount != 1) { // Child should have only made the getsyscount syscall
            printf("CASE 3A (FAILURE) - Child expected system call count to be 1, got %d\n", child_syscount);
        } else {
            printf("CASE 3A (SUCCESS) - Child system call count is correct: %d\n", child_syscount);
        }
        exit(0);
    } else {
        // PARENT PROCESS
        wait(0); // Wait for child to finish
        // Parent counter should continue independently
        int next_syscount = getsyscount();

        if (next_syscount != initial_syscount + 3) { // +3 because of fork, getsyscount and wait
            printf("CASE 3B (FAILURE) - Expected system call count to increase by 3. Initial: %d, Next: %d\n", initial_syscount, next_syscount);
        } else {
            printf("CASE 3B (SUCCESS) - System call count increased by 3. Initial: %d, Next: %d\n", initial_syscount, next_syscount);
        }
    }

}

// Test that failed system calls are also counted
void failed_syscalls_test() {

    printf("TEST CASE 4 : Failed System Calls Count Check\n");

    int initial_syscount = getsyscount();
    
    // Make some failed syscalls - they should still be counted
    kill(-1); // Invalid PID
    open("wrongfilename", 0); // File does not exist

    int next_syscount = getsyscount();

    if (next_syscount != initial_syscount + 3) { // +3 because of two failed syscalls + getsyscount
        printf("CASE 4 (FAILURE) - Expected system call count to increase by 3. Initial: %d, Next: %d\n", initial_syscount, next_syscount);
    } else {
        printf("CASE 4 (SUCCESS) - System call count increased by 3. Initial: %d, Next: %d\n", initial_syscount, next_syscount);
    }

}

// Test accurate counting with large number of system calls
void mass_syscall_test() {

    printf("TEST CASE 5 : Mass System Calls Count Check\n");

    int initial_syscount = getsyscount();
    
    // Make a large number of syscalls
    int num_calls = 1000;
    for (int i = 0; i < num_calls; i++) {
        getpid();
    }

    int next_syscount = getsyscount();

    if (next_syscount != initial_syscount + num_calls + 1) { // +1 for the final getsyscount call
        printf("CASE 5 (FAILURE) - Expected system call count to increase by %d. Initial: %d, Next: %d\n", num_calls + 1, initial_syscount, next_syscount);
    } else {
        printf("CASE 5 (SUCCESS) - System call count increased by %d. Initial: %d, Next: %d\n", num_calls + 1, initial_syscount, next_syscount);
    }

}

int main(void) {

    // Display initial syscall count (includes getsyscount itself)
    int initial_syscount = getsyscount();
    printf("Initial System Call Count: %d\n", initial_syscount);

    // Run all test cases
    elementary_test();
    different_syscalls_test();
    fork_test();
    failed_syscalls_test();
    mass_syscall_test();

    exit(0);

}