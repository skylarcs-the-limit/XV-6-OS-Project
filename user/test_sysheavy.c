#include "kernel/types.h"
#include "user/user.h"

int main()
{
    for(int i = 0; i < 3; i++){
        if(fork() == 0){
            while(1){
                getpid();
                getppid();
                printf("level: %d\n", getlevel());
                pause(100);
            }
        }
    }

    while(1){
        pause(100);
    }
}