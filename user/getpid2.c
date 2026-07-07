#include "user/user.h"

int
main(void)
{
    int pid2 = getpid2();
    printf("getpid2: %d\n", pid2);
    printf("getpid: %d\n", getpid());    
    exit(0);
}