#include "kernel/types.h"
#include "user/user.h"

int main()
{
    for(int i = 0; i < 3; i++){
        if(fork() == 0){
            while(1){
                for(volatile int j = 0; j < 200000000; j++);
                printf("level: %d\n", getlevel());
            }
        }
    }

    while(1);
}