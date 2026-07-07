#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main()
{
  int before = getsyscount();
  printf("Initial count: %d\n", before);

  // Make some syscalls
  getpid();
  getpid();
  getpid();
  getpid();
  getpid();

  int after = getsyscount();
  printf("After 5 getpid calls: %d\n", after);

  if(after > before)
    printf("PASS\n");
  else
    printf("FAIL\n");

  exit(0);
}
