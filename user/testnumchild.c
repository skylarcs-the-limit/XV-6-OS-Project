
#include "user/user.h"



int
main()
{
  printf("Initial children: %d\n", getnumchild());

  int pid1 = fork();
  if(pid1 == 0){
    pause(100);   
    exit(0);
  }

  int pid2 = fork();
  if(pid2 == 0){
    pause(100);   
    exit(0);
  }

  pause(10);  

  printf("Children after fork (should be 2): %d\n", getnumchild());

  wait(0);
  wait(0);

  printf("Children after wait (should be 0): %d\n", getnumchild());

  exit(0);
}
