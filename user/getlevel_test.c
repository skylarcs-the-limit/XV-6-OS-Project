/*
 * Test program for the getlevel() system call.
 * Tests initial process level, CPU-bound demotion, interactive retention,
 * global priority boost, and child process level initialization.
 * * Each test is wrapped in a fork() to guarantee an isolated, clean state.
 */

#include "kernel/types.h"
#include "user/user.h"

// Test Case 1: Basic test to check initial process level
void elementary_test() {
    printf("TEST CASE 1 : Basic Level Check\n");

    int pid = fork();
    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS
        int level = getlevel();

        if (level != 0) {
            printf("CASE 1 (FAILURE) - Expected initial level to be 0, got %d\n", level);
            exit(1);
        } else {
            printf("CASE 1 (SUCCESS) - Process successfully started at level 0.\n");
            exit(0);
        }
    } else {
        // PARENT PROCESS
        wait(0); // Wait for test to finish
    }
}

// Test Case 2: Test that CPU-bound processes are demoted
void demotion_test() {
    printf("TEST CASE 2 : CPU-Bound Demotion Check\n");

    int pid = fork();
    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS
        // Run a heavy, empty loop to consume CPU time without making system calls.
        // Volatile is used to prevent compiler optimization that might remove the loop entirely.
        for (volatile int i = 0; i < 500000000; i++) {
            // Pure CPU work, no syscalls (delta S = 0)
        }

        int level = getlevel();

        if (level == 0) {
            printf("CASE 2 (FAILURE) - Expected process to be demoted from Level 0, but remained at %d\n", level);
            exit(1);
        } else {
            printf("CASE 2 (SUCCESS) - CPU-bound process successfully demoted to level %d.\n", level);
            exit(0);
        }
    } else {
        // PARENT PROCESS
        wait(0);
    }
}

// Test Case 3: Test that interactive (syscall-heavy) processes retain their priority
void interactive_test() {
    printf("TEST CASE 3 : Interactive Process Retention Check\n");

    int pid = fork();
    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS
        // Run a loop that constantly makes cheap system calls.
        // delta S will be massive, far exceeding delta T.
        for (int i = 0; i < 20000; i++) {
            getpid();
        }

        int level = getlevel();

        if (level != 0) {
            printf("CASE 3 (FAILURE) - Expected interactive process to stay at Level 0, got demoted to %d\n", level);
            exit(1);
        } else {
            printf("CASE 3 (SUCCESS) - Interactive process retained high priority at level %d.\n", level);
            exit(0);
        }
    } else {
        // PARENT PROCESS
        wait(0);
    }
}

// Test Case 4: Test that global boost resets processes to Level 0
void boost_test() {
    printf("TEST CASE 4 : Global Priority Boost Check\n");

    int pid = fork();
    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS
        // 1. Become a CPU hog to get demoted
        for (volatile int i = 0; i < 500000000; i++) {}

        int pre_boost_level = getlevel();
        if (pre_boost_level == 0) {
            printf("CASE 4 (SETUP FAILED) - Could not demote process to test boost.\n");
            exit(1);
        }

        // 2. Wait for at least 128 timer ticks to trigger global_boost()
        pause(130);

        // 3. Check level after the boost
        int post_boost_level = getlevel();

        if (post_boost_level != 0) {
            printf("CASE 4 (FAILURE) - Expected level to reset to 0 after boost, remained at %d\n", post_boost_level);
            exit(1);
        } else {
            printf("CASE 4 (SUCCESS) - Process correctly boosted back to level 0.\n");
            exit(0);
        }
    } else {
        // PARENT PROCESS
        wait(0);
    }
}

// Test Case 5: Test that child processes start at Level 0 regardless of parent's level
void fork_separation_test() {
    printf("TEST CASE 5 : Child Process Initialization Check\n");

    int pid = fork();
    if (pid < 0) {
        printf("Error: fork failed\n");
        exit(1);
    }

    if (pid == 0) {
        // CHILD PROCESS 1 (Acts as the "Parent" for the actual test)

        // 1. Force this process to be demoted
        for (volatile int i = 0; i < 500000000; i++) {}

        // 2. Fork another child (the Grandchild)
        int grandchild_pid = fork();

        if (grandchild_pid < 0) {
            printf("Error: second fork failed\n");
            exit(1);
        }

        if (grandchild_pid == 0) {
            // GRANDCHILD PROCESS
            // Even though its parent is demoted, it should start fresh at Level 0
            int child_level = getlevel();

            if (child_level != 0) {
                printf("CASE 5 (FAILURE) - Expected child to start at Level 0, got %d\n", child_level);
                exit(1);
            } else {
                printf("CASE 5 (SUCCESS) - Child process correctly initialized at level 0.\n");
                exit(0);
            }
        } else {
            // CHILD PROCESS 1
            wait(0); // Wait for grandchild
            exit(0); // Finish test
        }
    } else {
        // PARENT PROCESS
        wait(0);
    }
}

int main(void) {
    printf("Starting getlevel() system call tests...\n\n");

    // Run all test cases sequentially
    elementary_test();
    demotion_test();
    interactive_test();
    boost_test();
    fork_separation_test();

    printf("\nAll getlevel() tests completed.\n");
    exit(0);
}