#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  printf("trace(-1) = %d\n", trace(-1));
  getpid();
  printf("trace(1<<30) = %d\n", trace(1 << 30));
  getpid();
  exit(0);
}