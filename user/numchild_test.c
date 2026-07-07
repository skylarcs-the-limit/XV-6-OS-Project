/*
 * Test program for the getnumchild() system call.
 * Tests counting alive children (excludes ZOMBIE and UNUSED processes).
 * Validates behavior with no children, zombie children, and multiple children.
 */

#include "kernel/types.h"
#include "user/user.h"

// Test that getnumchild returns 0 when process has no children
void no_children_test() {

    printf("TEST CASE 1 : No children\n");

    // Call getnumchild when no children exist
    int numchildren = getnumchild();
    if (numchildren != 0) {
        printf("CASE 1 (FAILURE) - Expected 0 children, got %d\n", numchildren);
        exit(1);
    } else {
        printf("CASE 1 (SUCCESS) - Number of children: %d\n", numchildren);
    }

}

// Test that zombie children are NOT counted (only alive children)
void zombie_child_test() {

    printf("TEST CASE 2 : Zombie Children\n");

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
        // Zombie children should NOT be counted by getnumchild
        int numchildren_zombie = getnumchild();
        if (numchildren_zombie != 0) {
            printf("CASE 2 (FAILURE) - Expected 0 alive children, got %d\n", numchildren_zombie);
            exit(1);
        } else {
            printf("CASE 2 (SUCCESS) - Number of alive children : %d\n", numchildren_zombie);
        }
        wait(0); // Wait for child to finish and clean up zombie
    }

}

// Test counting multiple alive children and verify count decreases as they are cleaned up
void multiple_children_test() {

    printf("TEST CASE 3 : Multiple Children with Zombies\n");

    int pid;

    int numforks = 5;
    // Create multiple child processes
    for (int i = 0; i < numforks; i++) {
        pid = fork();
        if (pid < 0) {
            printf("Error: fork failed\n");
            exit(1);
        }
        if (pid == 0) {
            // CHILD PROCESS
            // Stay alive with different sleep times to avoid simultaneous exits
            pause(10 + i*2);
            exit(0);
        }
    }

    // Verify all children are counted as alive
    int numchildren = getnumchild();
    if (numchildren != numforks) {
        printf("CASE 3 (FAILURE) - Expected %d alive children, got %d\n", numforks, numchildren);
        exit(1);
    } else {
        printf("CASE 3A (SUCCESS) - Number of alive children : %d\n", numchildren);
    }

    // Cleanup - verify count decreases as each child is reaped
    for (int i = 0; i < numforks; i++) {
        wait(0); // Wait for all children to finish and clean up zombies
        // After each wait, alive children count should decrease
        if (getnumchild() != numforks - i - 1) {
            printf("CASE 3 (FAILURE) - Expected %d alive children after cleanup, got %d\n", numforks - i - 1, getnumchild());
            exit(1);
        }
    }

    printf("CASE 3B (SUCCESS) - All children cleaned up successfully, no alive children remaining.\n");

}

int main(void) {

    // Run all test cases
    no_children_test();
    zombie_child_test();
    multiple_children_test();
    
    exit(0);

}