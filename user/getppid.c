#include "user/user.h"
int 
main(void){
    int ppid = getppid();
    printf("getppid: %d\n", ppid);
    printf("getpid: %d\n", getpid());
    exit(0);
}