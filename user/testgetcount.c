#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main()
{
  printf("Initial: %d\n", getsyscount());

  for(int i = 0; i < 10; i++)
    getpid();

  printf("After 10 syscalls: %d\n", getsyscount());

  for(int i = 0; i < 20; i++)
    getpid();

  printf("After 30 total syscalls: %d\n", getsyscount());

  exit(0);
}
