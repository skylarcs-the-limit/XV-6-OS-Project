/*
 * Test program for the getpid2() system call.
 * Tests that getpid2() returns the same value as getpid().
 */

#include "kernel/types.h"
#include "user/user.h"

// Test that getpid2() returns the correct process ID
void elementary_test() {

    printf("TEST CASE 1 : Basic PID Syscall\n");

    // Get PID using the new getpid2() system call
    int pid = getpid2();
    // Get PID using the original getpid() system call for comparison
    int actual_pid = getpid();

    // Verify both system calls return the same PID
    if (pid != actual_pid) {
        printf("CASE 1 (FAILURE) - PID mismatch. Expected: %d, Got: %d\n", actual_pid, pid);
        exit(1);
    } else {
        printf("CASE 1 (SUCCESS) - PID matches expected value: %d\n", actual_pid);
    }

}

int main(void) {

    // Run the test
    elementary_test();

    exit(0);

}