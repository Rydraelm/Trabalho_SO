#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  printf("ps: ainda nao implementado (ret=%d)\n", getprocs(0, 0));
  exit(0);
}