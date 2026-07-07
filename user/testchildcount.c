#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(void)
{
  int pid;
  int count;
  int invalid;

  pid = fork();

  if(pid == 0){
    int i = 0;
    while(i < 15){
      getpid();
      i = i + 1;
    }
    pause(50);   // keep child alive so parent can read count
    exit(0);
  }

  pause(10);     // let child run

  count = getchildsyscount(pid);
  printf("Child syscall count: %d\n", count);

  if(count > 0)
    printf("PASS\n");
  else
    printf("FAIL\n");

  wait(0);

  invalid = getchildsyscount(9999);
  printf("Invalid PID (should be -1): %d\n", invalid);

  exit(0);
}
